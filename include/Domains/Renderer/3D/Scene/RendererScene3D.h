#pragma once

#include "Domains/Renderer/3D/Materials/Material.h"
#include "Domains/Renderer/3D/Settings/Lights/ILight3D.h"
#include "Math/Vector/Vector4.h"
#include "../Materials/MaterialType.h"
#include "../Passes/BasePass3D.h"
#include "../Settings/Cameras/PoolCamera3D.h"
#include "../Settings/RenderContext3D.h"
#include "../Mesh/Renderable3D.h"
#include "../ForwardDeclaration.h"

#include "RHI/Base/Handles.h"
#include "Systems/Resource/ResourceSystem.h"
#include "Systems/Core/HasRequired.h"
#include "Systems/Time/TimeSystem.h"

#include "Domains/Core/DomainSystem.h"
#include "World/Data/DataPool.h"
#include "World/Data/Types.h"

#include <vector>
#include <memory>
#include <unordered_map>
#include <algorithm>

namespace Transform {
    class TransformDomain3D;
}

namespace Renderer::R3D {
    namespace Details {
        class MeshLoader : public Systems::HasRequired<Resources::ResourceSystem> {
        public:
            Resources::ResourceRef<Mesh> GetOrCreateMesh(const std::string& meshPath);
        };

        class Batching {
        private:
            struct InstanceLink {
                Passes::RenderMeshDesc* desc;
                World::Data::DataKey transformKey;
            };
            std::vector<InstanceLink> instanceLinks;

            std::unordered_map<Materials::MaterialType, std::vector<Passes::RenderBatch>> batchesFlat;
            bool isDirty = true;

        public:
            void BuildRenderableBatches(const std::vector<Renderable3D>& renderables);

            void MarkDirty() noexcept { isDirty = true; }

            const std::unordered_map<Materials::MaterialType, std::vector<Passes::RenderBatch>>& GetBatches() const noexcept {
                return batchesFlat;
            }
        };

        class WindowDraw {
        private:
            RHI::Handles::RenderTargetHandle renderTarget{};
            RHI::Handles::TextureHandle colorTex{};
            RHI::Handles::TextureHandle depthTex{};
            uint32_t width = 0;
            uint32_t height = 0;
            Vector4f clearColor{ 0.05f, 0.05f, 0.1f, 1.0f };

        public:
            void Init();
            void Shutdown();
            bool Resize(uint32_t newW, uint32_t newH);

            void Clear(RenderContext3D* context);
            void Present();

            RHI::Handles::RenderTargetHandle GetRenderTarget() const noexcept { return renderTarget; }
            uint32_t GetWidth() const noexcept { return width; }
            uint32_t GetHeight() const noexcept { return height; }

            void SetClearColor(const Vector4f& clearColor_) noexcept { clearColor = clearColor_; }
        };

        class PoolLight3D {
        private:
            std::vector<std::unique_ptr<Lights::ILight3D>> lights;

        public:
            template<typename T>
                requires (std::is_base_of_v<Lights::ILight3D, T>)
            T* AddLight(std::unique_ptr<T> light) {
                if (!light) return nullptr;

                T* rawPtr = light.get();
                lights.push_back(std::move(light));
                return rawPtr;
            }

            bool RemoveLight(const Lights::ILight3D* light) {
                if (!light) return false;

                auto it = std::ranges::find_if(lights, [light](const auto& ptr) {
                    return ptr.get() == light;
                });

                if (it != lights.end()) {
                    *it = std::move(lights.back());
                    lights.pop_back();
                    return true;
                }

                return false;
            }

            const std::vector<std::unique_ptr<Lights::ILight3D>>& GetLights() const noexcept {
                return lights;
            }
        };

        class PoolPass3D {
        private:
            std::unordered_map<Materials::MaterialType, std::unique_ptr<Passes::BasePass3D>> passes;
            bool isInitialized = false;

        public:
            template<typename T>
                requires (std::is_base_of_v<Passes::BasePass3D, T>)
            T* RegisterPass(std::unique_ptr<T> pass) {
                if (!pass) return nullptr;

                const auto type = pass->GetType();
                if (auto it = passes.find(type); it != passes.end() && it->second) {
                    it->second->Shutdown();
                }

                T* raw = pass.get();
                passes[type] = std::move(pass);
                if (isInitialized) raw->Init();
                return raw;
            }

            template<typename T>
                requires (std::is_base_of_v<Passes::BasePass3D, T>)
            void UnregisterPass(T* pass) {
                if (!pass) return;

                auto it = passes.find(pass->GetType());
                if (it != passes.end() && it->second.get() == pass) {
                    if (isInitialized) it->second->Shutdown();
                    passes.erase(it);
                }
            }

            void InitAll() {
                for (auto& [type, pass] : passes) {
                    if (pass) pass->Init();
                }
                isInitialized = true;
            }

            void ShutdownAll() {
                for (auto& [type, pass] : passes) {
                    if (pass) pass->Shutdown();
                }
                passes.clear();
                isInitialized = false;
            }

            const std::unordered_map<Materials::MaterialType, std::unique_ptr<Passes::BasePass3D>>& GetPasses() const noexcept {
                return passes;
            }
        };

        class PoolRenderable3D : public World::Data::DataPool<Renderable3D, PoolRenderable3D> {
        private:
            Batching& batching;
            MeshLoader& meshLoader;

        public:
            explicit PoolRenderable3D(Batching& batchingRef, MeshLoader& meshLoaderRef) noexcept
                : batching(batchingRef), meshLoader(meshLoaderRef) {}

            World::Data::DataId AddData(Renderable3D&& data) {
                if (!data.meshPath.empty() && !data.mesh.IsValid()) {
                    data.mesh = meshLoader.GetOrCreateMesh(data.meshPath);
                }
                auto id = World::Data::DataPool<Renderable3D, PoolRenderable3D>::AddData(std::move(data));
                batching.MarkDirty();
                return id;
            }

            void SetMeshPath(const std::string& path, World::Data::DataId id) {
                auto* data = GetDataPtr(id);
                if (!data) return;
                if (data->meshPath == path && data->mesh.IsValid()) return;

                data->meshPath = path;
                data->mesh = meshLoader.GetOrCreateMesh(path);
                batching.MarkDirty();
            }

            template<typename T>
                requires (std::is_base_of_v<Materials::Material, T>)
            T* AddMaterial(std::unique_ptr<T> material, World::Data::DataId id) {
                auto* data = GetDataPtr(id);
                if (!data || !material) return nullptr;

                auto* ptr = material.get();
                data->materials.push_back(std::move(material));
                batching.MarkDirty();
                return ptr;
            }

            void RemoveMaterial(Materials::Material* material, World::Data::DataId id) {
                if (!material) return;

                auto* data = GetDataPtr(id);
                if (!data) return;

                const size_t removed = std::erase_if(data->materials, [material](const auto& ptr) {
                    return ptr.get() == material;
                });

                if (removed > 0) batching.MarkDirty();
            }

            void NotifyChanged() noexcept {
                batching.MarkDirty();
            }
        };
    }

    class RendererScene3D : public Domains::IDomainSystem, public Systems::HasRequired<TimeSystem, Resources::ResourceSystem> {
    private:
        Details::MeshLoader meshLoader;
        Details::Batching batching;

        Details::PoolPass3D passes;
        Details::PoolLight3D lights;
        Details::PoolRenderable3D renderables{ batching, meshLoader };
        PoolCamera3D cameras;

        Details::WindowDraw windowDraw;

        bool isInitialized = false;
        std::unique_ptr<RenderContext3D> context;

        void InitDefault();
        void GenerateNewContext();

    public:
        RendererScene3D() {
            context = std::make_unique<RenderContext3D>();
        }
        ~RendererScene3D() = default;

        void StartDomain() override;
        void EndFrameDomain() override;
        void DestroyDomain() override;

        RenderContext3D* GetContext() noexcept { return context.get(); }
        const RenderContext3D* GetContext() const noexcept { return context.get(); }

        Details::PoolPass3D& GetPasses() noexcept { return passes; }
        Details::PoolLight3D& GetLights() noexcept { return lights; }
        Details::PoolRenderable3D& GetRenderables() noexcept { return renderables; }
        PoolCamera3D& GetCameras() noexcept { return cameras; }
        Details::MeshLoader& GetMeshLoader() noexcept { return meshLoader; }
        Details::Batching& GetBatching() noexcept { return batching; }
        Details::WindowDraw& GetWindowDraw() noexcept { return windowDraw; }
    };
}