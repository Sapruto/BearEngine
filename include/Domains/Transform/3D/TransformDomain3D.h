#pragma once

#include "../../Core/DomainSystem.h"
#include "Math/Matrix/Matrix4x4.h"
#include "World/Data/Types.h"
#include "World/Data/DataPool.h"
#include "World/Data/DataContainer.h"

#include "Transform3D.h"

#include <cmath>
#include <vector>

namespace Transform {
    class TransformDomain3D : public Domains::IDomainSystem, public World::Data::DataPool<Transform3D, TransformDomain3D> {
    private:
        struct TransformCache {
            World::Data::DataId transform;

            Vector3f worldPosition = Vector3f::Zero();
            Vector3f worldScale = Vector3f::One();
            Quaternionf worldRotation = Quaternionf::Identity();

            Matrix4x4f matrix = Matrix4x4f::Identity();

            bool isDirty = true;

            std::vector<World::Data::DataId> parents = {};
            std::vector<World::Data::DataId> childrens = {};
        };

        mutable std::vector<TransformCache> caches;

        TransformCache* GetOrCreateCache(World::Data::DataId id) {
            if (!GetDataPtr(id)) {
                return nullptr;
            }

            const auto idx = World::Data::GetIndex(id);
            if (idx >= caches.size()) {
                caches.resize(static_cast<size_t>(idx) + 1);
            }

            TransformCache& cache = caches[idx];
            if (cache.transform != id) {
                cache = TransformCache{};
                cache.transform = id;
            }

            return &cache;
        }

        void MarkDirty(World::Data::DataId id) {
            TransformCache* cache = GetOrCreateCache(id);
            if (!cache || cache->isDirty) return;

            cache->isDirty = true;

            std::vector<World::Data::DataId> childrenCopy = cache->childrens;
            for (auto child : childrenCopy) {
                MarkDirty(child);
            }
        }

        bool ComputeAverageParents(const std::vector<World::Data::DataId>& parents,
            Vector3f& outPos,
            Vector3f& outScale,
            Quaternionf& outRot
        ) {
            outPos = Vector3f::Zero();
            outScale = Vector3f::Zero();

            float sumW = 0.0f;
            float sumX = 0.0f;
            float sumY = 0.0f;
            float sumZ = 0.0f;

            Quaternionf firstRot = Quaternionf::Identity();
            int validCount = 0;

            for (World::Data::DataId parentId : parents) {
                if (!GetDataPtr(parentId)) continue;

                UpdateCache(parentId);
                TransformCache* pCache = GetOrCreateCache(parentId);
                if (!pCache) continue;

                outPos = outPos + pCache->worldPosition;
                outScale = outScale + pCache->worldScale;

                Quaternionf q = pCache->worldRotation;
                if (validCount == 0) {
                    firstRot = q;
                }
                else {
                    float dot = firstRot.scalar * q.scalar +
                                firstRot.ratioVec.x * q.ratioVec.x +
                                firstRot.ratioVec.y * q.ratioVec.y +
                                firstRot.ratioVec.z * q.ratioVec.z;

                    if (dot < 0.0f) {
                        q.scalar = -q.scalar;
                        q.ratioVec = -q.ratioVec;
                    }
                }

                sumW += q.scalar;
                sumX += q.ratioVec.x;
                sumY += q.ratioVec.y;
                sumZ += q.ratioVec.z;
                ++validCount;
            }

            if (validCount == 0) {
                return false;
            }

            const float inv = 1.0f / static_cast<float>(validCount);
            outPos = outPos * inv;
            outScale = outScale * inv;

            outRot.scalar = sumW;
            outRot.ratioVec = Vector3f(sumX, sumY, sumZ);
            outRot = outRot.Normalized();

            return true;
        }

        void UpdateCache(World::Data::DataId id) {
            Transform3D* local = GetDataPtr(id);
            TransformCache* cache = GetOrCreateCache(id);
            if (!local || !cache || !cache->isDirty) return;

            Vector3f gp = local->position;
            Vector3f gs = local->scale;
            Quaternionf gr = local->rotation;

            if (!cache->parents.empty()) {
                Vector3f avgPos, avgScale;
                Quaternionf avgRot;

                std::vector<World::Data::DataId> parentsCopy = cache->parents;

                if (ComputeAverageParents(parentsCopy, avgPos, avgScale, avgRot)) {
                    gs = Vector3f(gs.x * avgScale.x, gs.y * avgScale.y, gs.z * avgScale.z);

                    Vector3f scaledLocal(gp.x * avgScale.x, gp.y * avgScale.y, gp.z * avgScale.z);
                    gp = avgPos + avgRot.RotateVector(scaledLocal);

                    gr = (avgRot * gr).Normalized();
                }
                cache = GetOrCreateCache(id);
            }

            cache->worldPosition = gp;
            cache->worldScale = gs;
            cache->worldRotation = gr;

            Matrix4x4f m = Matrix4x4f::Identity();

            float xx = gr.ratioVec.x * gr.ratioVec.x;
            float yy = gr.ratioVec.y * gr.ratioVec.y;
            float zz = gr.ratioVec.z * gr.ratioVec.z;
            float xy = gr.ratioVec.x * gr.ratioVec.y;
            float xz = gr.ratioVec.x * gr.ratioVec.z;
            float yz = gr.ratioVec.y * gr.ratioVec.z;
            float wx = gr.scalar * gr.ratioVec.x;
            float wy = gr.scalar * gr.ratioVec.y;
            float wz = gr.scalar * gr.ratioVec.z;

            m(0, 0) = (1.0f - 2.0f * (yy + zz)) * gs.x;
            m(0, 1) = (2.0f * (xy - wz)) * gs.x;
            m(0, 2) = (2.0f * (xz + wy)) * gs.x;
            m(0, 3) = gp.x;

            m(1, 0) = (2.0f * (xy + wz)) * gs.y;
            m(1, 1) = (1.0f - 2.0f * (xx + zz)) * gs.y;
            m(1, 2) = (2.0f * (yz - wx)) * gs.y;
            m(1, 3) = gp.y;

            m(2, 0) = (2.0f * (xz - wy)) * gs.z;
            m(2, 1) = (2.0f * (yz + wx)) * gs.z;
            m(2, 2) = (1.0f - 2.0f * (xx + yy)) * gs.z;
            m(2, 3) = gp.z;

            cache->matrix = m;
            cache->isDirty = false;
        }

        void UpdateCacheConst(World::Data::DataId id) const {
            const_cast<TransformDomain3D*>(this)->UpdateCache(id);
        }

        void OnHierarchy() {
            //TODO добавить иерархию тут загатовка есть уже по коду но добавить здесбь евент который будет происходить на событие иерархии кроме того сделать в иерархии механику чтобы можно было подключать евенты на некоторое событие(добавление/удаление зависимых и управляющих объектов)
        }
    
    public:
        TransformDomain3D() = default;

        void ChangeLocalPosition(World::Data::DataId id, const Vector3f& change) {
            auto* data = GetDataPtr(id);
            if (!data) return;

            data->position += change;
            MarkDirty(id);
        }
        void ChangeLocalScale(World::Data::DataId id, const Vector3f& change) {
            auto* data = GetDataPtr(id);
            if (!data) return;

            data->scale += change;
            MarkDirty(id);
        }
        void ChangeLocalRotation(World::Data::DataId id, const Quaternionf& change) {
            auto* data = GetDataPtr(id);
            if (!data) return;

            data->rotation = (change * data->rotation).Normalized();
            MarkDirty(id);
        }
        void ChangeLocalRotation(World::Data::DataId id, float angle, const Vector3f& axis) {
            Quaternionf q = Quaternionf::CreateRotation(angle, axis);
            ChangeLocalRotation(id, q);
        }
        void RotateLocal(World::Data::DataId id, float pitch, float yaw, float roll) {
            Quaternionf qx = Quaternionf::CreateRotation(pitch, Vector3f(1.0f, 0.0f, 0.0f));
            Quaternionf qy = Quaternionf::CreateRotation(yaw,   Vector3f(0.0f, 1.0f, 0.0f));
            Quaternionf qz = Quaternionf::CreateRotation(roll,  Vector3f(0.0f, 0.0f, 1.0f));

            ChangeLocalRotation(id, qz * qy * qx);
        }

        void SetLocalPosition(World::Data::DataId id, const Vector3f& position) {
            auto* data = GetDataPtr(id);
            if (!data) return;

            data->position = position;
            MarkDirty(id);
        }
        void SetLocalScale(World::Data::DataId id, const Vector3f& scale) {
            auto* data = GetDataPtr(id);
            if (!data) return;

            data->scale = scale;
            MarkDirty(id);
        }
        void SetLocalRotation(World::Data::DataId id, const Quaternionf& rotation) {
            auto* data = GetDataPtr(id);
            if (!data) return;

            data->rotation = rotation;
            MarkDirty(id);
        }

        void SetGlobalPositionAsLocal(World::Data::DataId id, const Vector3f& position, bool considerParents = true) {
            TransformCache* cache = GetOrCreateCache(id);
            if (!cache) return;

            Vector3f localPos = position;

            if (considerParents && !cache->parents.empty()) {
                Vector3f avgPos, avgScale;
                Quaternionf avgRot;

                std::vector<World::Data::DataId> parentsCopy = cache->parents;

                if (ComputeAverageParents(parentsCopy, avgPos, avgScale, avgRot)) {
                    Vector3f diff = position - avgPos;
                    Vector3f invRot = avgRot.Inverse().RotateVector(diff);
                    localPos = Vector3f(
                        avgScale.x != 0.0f ? invRot.x / avgScale.x : invRot.x,
                        avgScale.y != 0.0f ? invRot.y / avgScale.y : invRot.y,
                        avgScale.z != 0.0f ? invRot.z / avgScale.z : invRot.z
                    );
                }
            }

            SetLocalPosition(id, localPos);
        }

        void SetGlobalScaleAsLocal(World::Data::DataId id, const Vector3f& scale, bool considerParents = true) {
            TransformCache* cache = GetOrCreateCache(id);
            if (!cache) return;

            Vector3f localScale = scale;

            if (considerParents && !cache->parents.empty()) {
                Vector3f avgPos, avgScale;
                Quaternionf avgRot;

                std::vector<World::Data::DataId> parentsCopy = cache->parents;

                if (ComputeAverageParents(parentsCopy, avgPos, avgScale, avgRot)) {
                    localScale = Vector3f(
                        avgScale.x != 0.0f ? scale.x / avgScale.x : scale.x,
                        avgScale.y != 0.0f ? scale.y / avgScale.y : scale.y,
                        avgScale.z != 0.0f ? scale.z / avgScale.z : scale.z
                    );
                }
            }

            SetLocalScale(id, localScale);
        }

        void SetGlobalRotationAsLocal(World::Data::DataId id, const Quaternionf& rotation, bool considerParents = true) {
            TransformCache* cache = GetOrCreateCache(id);
            if (!cache) return;

            Quaternionf localRot = rotation;

            if (considerParents && !cache->parents.empty()) {
                Vector3f avgPos, avgScale;
                Quaternionf avgRot;

                std::vector<World::Data::DataId> parentsCopy = cache->parents;

                if (ComputeAverageParents(parentsCopy, avgPos, avgScale, avgRot)) {
                    localRot = (avgRot.Inverse() * rotation).Normalized();
                }
            }

            SetLocalRotation(id, localRot);
        }

        Vector3f GetLocalPosition(World::Data::DataId id) const {
            const auto* data = GetDataPtrConst(id);
            return data ? data->position : Vector3f::Zero();
        }

        Vector3f GetLocalScale(World::Data::DataId id) const {
            const auto* data = GetDataPtrConst(id);
            return data ? data->scale : Vector3f::One();
        }

        Quaternionf GetLocalRotation(World::Data::DataId id) const {
            const auto* data = GetDataPtrConst(id);
            return data ? data->rotation : Quaternionf::Identity();
        }

        Vector3f GetGlobalPosition(World::Data::DataId id) const {
            if (!GetDataPtrConst(id)) return Vector3f::Zero();
            UpdateCacheConst(id);
            return caches[World::Data::GetIndex(id)].worldPosition;
        }

        Vector3f GetGlobalScale(World::Data::DataId id) const {
            if (!GetDataPtrConst(id)) return Vector3f::One();
            UpdateCacheConst(id);
            return caches[World::Data::GetIndex(id)].worldScale;
        }

        Quaternionf GetGlobalRotation(World::Data::DataId id) const {
            if (!GetDataPtrConst(id)) return Quaternionf::Identity();
            UpdateCacheConst(id);
            return caches[World::Data::GetIndex(id)].worldRotation;
        }

        Matrix4x4f GetMatrix(World::Data::DataId id) const {
            if (!GetDataPtrConst(id)) return Matrix4x4f::Identity();
            UpdateCacheConst(id);
            return caches[World::Data::GetIndex(id)].matrix;
        }

        Vector3f GetLocalPosition(const World::Data::DataContainer& c) const { return GetLocalPosition(GetTransformId(c)); }
        Vector3f GetLocalScale(const World::Data::DataContainer& c) const { return GetLocalScale(GetTransformId(c)); }
        Quaternionf GetLocalRotation(const World::Data::DataContainer& c) const { return GetLocalRotation(GetTransformId(c)); }

        Vector3f GetGlobalPosition(const World::Data::DataContainer& c) const { return GetGlobalPosition(GetTransformId(c)); }
        Vector3f GetGlobalScale(const World::Data::DataContainer& c) const { return GetGlobalScale(GetTransformId(c)); }
        Quaternionf GetGlobalRotation(const World::Data::DataContainer& c) const { return GetGlobalRotation(GetTransformId(c)); }
        Matrix4x4f GetMatrix(const World::Data::DataContainer& c) const { return GetMatrix(GetTransformId(c)); }

        Vector3f Forward(World::Data::DataId id) const { return GetGlobalRotation(id).RotateVector(Vector3f(0.0f, 0.0f, 1.0f)); }
        Vector3f Backward(World::Data::DataId id) const { return -Forward(id); }
        Vector3f Right(World::Data::DataId id) const { return GetGlobalRotation(id).RotateVector(Vector3f(1.0f, 0.0f, 0.0f)); }
        Vector3f Left(World::Data::DataId id) const { return -Right(id); }
        Vector3f Up(World::Data::DataId id) const { return GetGlobalRotation(id).RotateVector(Vector3f(0.0f, 1.0f, 0.0f)); }
        Vector3f Down(World::Data::DataId id) const { return -Up(id); }

        void LookAt(World::Data::DataId id, const Vector3f& target) {
            if (!GetDataPtrConst(id)) return;

            Vector3f dir = target - GetGlobalPosition(id);
            if (dir.Magnitude() < 0.0001f) return;
            dir = dir.Normalized();

            Vector3f up(0.0f, 1.0f, 0.0f);
            if (std::fabs(dir.Dot(up)) > 0.9999f) {
                up = Vector3f(1.0f, 0.0f, 0.0f);
            }

            Vector3f z = dir;
            Vector3f x = up.Cross(z).Normalized();
            Vector3f y = z.Cross(x).Normalized();

            Matrix4x4f m = Matrix4x4f::Identity();
            m(0, 0) = x.x; m(0, 1) = y.x; m(0, 2) = z.x;
            m(1, 0) = x.y; m(1, 1) = y.y; m(1, 2) = z.y;
            m(2, 0) = x.z; m(2, 1) = y.z; m(2, 2) = z.z;

            Quaternionf worldQ = Quaternionf::CreateFromMatrix(m);
            SetGlobalRotationAsLocal(id, worldQ, true);
        }

        World::Data::DataId GetTransformId(const World::Data::DataContainer& container) const {
            const World::Data::PoolId myPoolId = GetPoolId();
            for (const auto& key : container.dataKeys) {
                if (key.poolId == myPoolId) {
                    return key.dataId;
                }
            }
            return World::Data::DataId{};
        }
    };
}