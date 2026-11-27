#pragma once

#include "../Core/DomainSystem.h"
#include "World/Hierarchy/HierarchySystem.h"
#include "World/Data/DataPool.h"
#include "World/Data/DataContainer.h"

#include "Transform3D.h"

namespace Transform {
    class TransformDomain3D : public Domains::IDomainSystem, public World::Data::DataPool<Transform3D> {
    private:
        void UpdateTransform(Transform3D& transform) {
            if (!transform.IsDirty()) return;

            Vector3f gp = transform.fieldPosition.GetValue();
            Vector3f gs = transform.fieldScale.GetValue();
            Quaternionf gr = transform.fieldRotation.GetValue();

            World::Objects::Object* object;
            World::HierarchySystem* sys;
            if (sys) {
                std::vector<World::Objects::Object*> ps = sys->GetParents(object);
                if (!ps.empty()) {
                    for (auto current : ps) {
                        World::Data::DataContainer* data = current->GetModel<World::Data::DataContainer>();
                        if (!data) continue;
                        Transform3D* pt = GetDataPtr(*data);
                        if (!pt) continue;
                        Vector3f pgs = pt->GetGlobalScale();
                        gs = Vector3f(gs.x * pgs.x, gs.y * pgs.y, gs.z * pgs.z);

                        Vector3f scaledLocal(
                            gp.x * pgs.x,
                            gp.y * pgs.y,
                            gp.z * pgs.z
                        );
                        Vector3f rp = pt->GetGlobalRotation().RotateVector(scaledLocal);
                        gp = pt->GetGlobalPosition() + rp;

                        gr = (pt->GetGlobalRotation() * gr).Normalized();
                    }
                }
            }

            transform.cachedMatrix = Matrix4x4f::Identity();

            float xx = gr.ratioVec.x * gr.ratioVec.x;
            float yy = gr.ratioVec.y * gr.ratioVec.y;
            float zz = gr.ratioVec.z * gr.ratioVec.z;
            float xy = gr.ratioVec.x * gr.ratioVec.y;
            float xz = gr.ratioVec.x * gr.ratioVec.z;
            float yz = gr.ratioVec.y * gr.ratioVec.z;
            float wx = gr.scalar * gr.ratioVec.x;
            float wy = gr.scalar * gr.ratioVec.y;
            float wz = gr.scalar * gr.ratioVec.z;

            transform.cachedMatrix(0, 0) = (1 - 2 * (yy + zz)) * gs.x;
            transform.cachedMatrix(0, 1) = (2 * (xy - wz)) * gs.x;
            transform.cachedMatrix(0, 2) = (2 * (xz + wy)) * gs.x;
            transform.cachedMatrix(0, 3) = gp.x;

            transform.cachedMatrix(1, 0) = (2 * (xy + wz)) * gs.y;
            transform.cachedMatrix(1, 1) = (1 - 2 * (xx + zz)) * gs.y;
            transform.cachedMatrix(1, 2) = (2 * (yz - wx)) * gs.y;
            transform.cachedMatrix(1, 3) = gp.y;

            transform.cachedMatrix(2, 0) = (2 * (xz - wy)) * gs.z;
            transform.cachedMatrix(2, 1) = (2 * (yz + wx)) * gs.z;
            transform.cachedMatrix(2, 2) = (1 - 2 * (xx + yy)) * gs.z;
            transform.cachedMatrix(2, 3) = gp.z;

            transform.cachedMatrix(3, 0) = 0;
            transform.cachedMatrix(3, 1) = 0;
            transform.cachedMatrix(3, 2) = 0;
            transform.cachedMatrix(3, 3) = 1;

            transform.isDirty = false;
        }

    public:
        void EndFrameDomain() {
            for (Transform3D& transform : allData) {
                if (transform.IsDirty()) {
                    UpdateTransform(transform);
                }
            }
        }
    };
}