#include "Domains/Renderer/3D/Scene/RendererScene3D.h"

#include "Domains/Renderer/3D/Materials/DefaultMaterial.h"
#include "Domains/Renderer/3D/Materials/Material.h"
#include "Domains/Renderer/3D/Materials/MaterialType.h"
#include "Domains/Renderer/3D/Passes/BasePass3D.h"
#include "Domains/Renderer/3D/Passes/DefaultPass.h"

#include "Domains/Renderer/3D/Mesh/Renderable3D.h"
#include "Domains/Renderer/3D/Settings/RenderContext3D.h"
#include "Domains/Renderer/3D/Settings/Cameras/Camera3D.h"
#include "Domains/Renderer/3D/Settings/Cameras/PoolCamera3D.h"
#include "Domains/Renderer/3D/Settings/Lights/ILight3D.h"

#include "Domains/Renderer/3D/Utilities/Frustum.h"
#include "Domains/Renderer/RenderBackendAllias.h"

#include "Domains/Transform/3D/TransformDomain3D.h"
#include "Systems/Time/TimeSystem.h"
#include "Systems/Resource/ResourceSystem.h"
#include "RHI/RuntimeRHI.h"
#include "RHI/Base/Contracts/ResourceExecutorResult.h"
#include "RHI/Base/Contracts/DrawExecutorParams.h"
#include "RHI/Base/Contracts/SwapChainExecutorParams.h"
#include "RHI/Base/Executors/ExecutorQueueRHI.h"

using namespace RHI;
using namespace RHI::FabricRHI;
using namespace RHI::Executors::ResourceExecutor;
using namespace RHI::Executors::DrawExecutor;
using namespace RHI::Executors::SwapChainExecutor;

using namespace Renderer::R3D;
using namespace Renderer::R3D::Details;
using namespace Renderer::R3D::Passes;
using namespace Renderer::R3D::Materials;
using namespace Renderer::R3D::Utilities;

void RendererScene3D::InitDefault() {
    passes.RegisterPass<DefaultPass>(std::make_unique<DefaultPass>());

    renderables.ForEach([this](Renderable3D& r3d, World::Data::DataId id) {
        if (r3d.materials.empty()) {
            renderables.AddMaterial(std::make_unique<DefaultMaterial>(), id);
        }
    });
}

void RendererScene3D::GenerateNewContext() {
    if (!context) return;

    auto currentCamera = cameras.GetCurrentCamera();
    if (!currentCamera) return;

    context->view = cameras.GetViewMatrix(currentCamera);
    context->projection = cameras.GetProjectionMatrix(context->aspect);
    context->viewPosition = cameras.GetCameraPosition(currentCamera);

    Matrix4x4f vp = context->projection * context->view;
    ExtractFrustumPlanes(vp, context->frustumPlanes);

    if (context->viewportWidth == 0 || context->viewportHeight == 0) {
        if (auto* win = RuntimeRHI::GetInstance().Window()) {
            context->SetViewportSize(win->GetWidth(), win->GetHeight());
        }
    }

    const auto& lightList = lights.GetLights();
    context->lights.clear();
    context->lights.reserve(lightList.size());
    for (const auto& light : lightList) {
        if (!light) continue;
        context->lights.push_back(light->GetLightData());
    }

    auto& time = GetRequired<TimeSystem>();
    context->time = time.TimeScale();
}

void RendererScene3D::StartDomain() {
    if (isInitialized) return;

    windowDraw.Init();
    InitDefault();
    passes.InitAll();
    isInitialized = true;
}

void RendererScene3D::EndFrameDomain() {
    if (!isInitialized || !context) return;

    auto* win = RuntimeRHI::GetInstance().Window();
    if (!win) return;
    const uint32_t winW = win->GetWidth();
    const uint32_t winH = win->GetHeight();
    if (winW == 0 || winH == 0) return;
    if (winW != context->viewportWidth || winH != context->viewportHeight) {
        if (!windowDraw.Resize(winW, winH)) return;
        context->SetViewportSize(winW, winH);
    }

    batching.BuildRenderableBatches(renderables.GetAllData(), meshLoader);
    GenerateNewContext();

    windowDraw.Clear(context.get());

    const auto& batchesMap = batching.GetBatches();
    for (auto& [type, pass] : passes.GetPasses()) {
        if (!pass) continue;
        auto it = batchesMap.find(type);
        if (it == batchesMap.end() || it->second.empty()) continue;

        pass->BeginFrame(context.get());
        pass->DrawFrame(it->second);
    }

    windowDraw.Present();
}

void RendererScene3D::DestroyDomain() {
    windowDraw.Shutdown();
    passes.ShutdownAll();
    isInitialized = false;
}

Mesh* MeshLoader::GetOrCreateMesh(std::string meshPath) {
    if (meshPath.empty()) return nullptr;

    auto& resourceSystem = GetRequired<ResourceSystem>();

    Mesh* mesh = resourceSystem.GetResourceAs<Mesh>(meshPath);
    if (!mesh) {
        resourceSystem.LoadResource(meshPath, ResourceType::Mesh);
        mesh = resourceSystem.GetResourceAs<Mesh>(meshPath);
    }
    return mesh;
}

void Batching::BuildRenderableBatches(
    const std::vector<Renderable3D>& renderables,
    MeshLoader& meshLoader
) {
    if (isDirty) {
        for (auto& [type, vec] : batchesFlat) vec.clear();
        instanceLinks.clear();

        std::unordered_map<Materials::MaterialType, std::unordered_map<Mesh*, size_t>> lookup;

        struct TempLink {
            Materials::MaterialType type;
            size_t batchIdx;
            size_t instIdx;
            World::Data::DataKey key;
        };
        std::vector<TempLink> tempLinks;

        for (const auto& r3d : renderables) {
            Mesh* mesh = meshLoader.GetOrCreateMesh(r3d.meshPath);
            if (!mesh) continue;

            for (const auto& mat : r3d.materials) {
                if (!mat) continue;

                const auto t = mat->GetType();
                auto& vec = batchesFlat[t];
                auto& idx = lookup[t];

                auto [it, inserted] = idx.try_emplace(mesh, vec.size());
                if (inserted) {
                    vec.emplace_back(Passes::RenderBatch{ mesh });
                }

                const size_t batchIdx = it->second;
                const size_t instIdx = vec[batchIdx].instances.size();
                vec[batchIdx].instances.emplace_back(mat.get(), Matrix4x4f{});
                tempLinks.push_back({ t, batchIdx, instIdx, r3d.transformKey });
            }
        }

        instanceLinks.reserve(tempLinks.size());
        for (const auto& link : tempLinks) {
            instanceLinks.push_back({
                &batchesFlat[link.type][link.batchIdx].instances[link.instIdx],
                link.key
            });
        }

        isDirty = false;
    }

    Transform::TransformDomain3D* cachedPool = nullptr;
    World::Data::PoolId cachedPoolId{};

    for (const auto& link : instanceLinks) {
        if (!cachedPool || cachedPoolId != link.transformKey.poolId) {
            cachedPoolId = link.transformKey.poolId;
            cachedPool = World::Data::DataContext::Get().GetPool<Transform::TransformDomain3D>(cachedPoolId);
        }
        if (cachedPool) {
            link.desc->modelMatrix = cachedPool->GetMatrix(link.transformKey.dataId);
        }
    }
}

void WindowDraw::Init() {
    auto* window = RuntimeRHI::GetInstance().Window();
    Resize(window ? window->GetWidth() : 1280, window ? window->GetHeight() : 720);
}

bool WindowDraw::Resize(uint32_t newW, uint32_t newH) {
    if (newW == 0 || newH == 0) return false;
    if (newW == width && newH == height && renderTarget.id != 0) return true;

    auto& rhi = RuntimeRHI::GetInstance();
    if (!rhi.IsInitialized()) return false;

    Shutdown();

    width = newW;
    height = newH;

    auto* queue = rhi.Queue();
    auto* executors = static_cast<ExecutorsOwnerT<Renderer::Base::Backend>*>(rhi.Executors());
    auto* resourceExecutor = executors->GetResourceExecutor();

    auto* swapChainExecutor = executors->GetSwapChainExecutor();

    SwapChainResizeParams resizeParams{};
    resizeParams.newWidth = width;
    resizeParams.newHeight = height;

    swapChainExecutor->AddT<SwapChainResizeParams>(std::move(resizeParams))
        .RemoveAfterExecute().MarkProcess().Commit();

    {
        TextureDesc desc{};
        desc.width = width;
        desc.height = height;
        desc.format = Format::UBYTE4N;
        desc.usage = TextureUsage::COLOR_ATTACHMENT | TextureUsage::SAMPLED;
        desc.samples = SampleCount::COUNT_1;
        desc.debugName = "SceneColor";

        auto id = resourceExecutor->AddT<CreateTextureParams>(CreateTextureParams{ desc })
            .RemoveAfterExecute().MarkProcess().Commit();
        resourceExecutor->SubscribeOnce(id, [&](const std::vector<ResourceExecuteResult>& results) {
            for (const auto& res : results) {
                if (auto* tex = std::get_if<CreateTextureResult>(&res.data)) colorTex = tex->handle;
            }
        });
    }

    {
        TextureDesc desc{};
        desc.width = width;
        desc.height = height;
        desc.format = Format::DEPTH24_STENCIL8;
        desc.usage = TextureUsage::DEPTH_STENCIL;
        desc.samples = SampleCount::COUNT_1;
        desc.debugName = "SceneDepth";

        auto id = resourceExecutor->AddT<CreateTextureParams>(CreateTextureParams{ desc })
            .RemoveAfterExecute().MarkProcess().Commit();
        resourceExecutor->SubscribeOnce(id, [&](const std::vector<ResourceExecuteResult>& results) {
            for (const auto& res : results) {
                if (auto* tex = std::get_if<CreateTextureResult>(&res.data)) depthTex = tex->handle;
            }
        });
    }

    queue->Execute();

    {
        RenderTargetDesc desc{};
        desc.colorAttachments = { colorTex };
        desc.depthStencilAttachment = depthTex;
        desc.width = width;
        desc.height = height;
        desc.samples = SampleCount::COUNT_1;
        desc.debugName = "SceneRT";

        auto id = resourceExecutor->AddT<CreateRenderTargetParams>(CreateRenderTargetParams{ desc })
            .RemoveAfterExecute().MarkProcess().Commit();
        resourceExecutor->SubscribeOnce(id, [&](const std::vector<ResourceExecuteResult>& results) {
            for (const auto& res : results) {
                if (auto* rt = std::get_if<CreateRenderTargetResult>(&res.data)) renderTarget = rt->handle;
            }
        });
    }

    queue->Execute();
    return renderTarget.id != 0;
}

void WindowDraw::Shutdown() {
    auto& rhi = RuntimeRHI::GetInstance();
    if (!rhi.IsInitialized()) return;

    auto* executors = static_cast<ExecutorsOwnerT<Renderer::Base::Backend>*>(rhi.Executors());
    auto* resourceExecutor = executors->GetResourceExecutor();

    bool destroyed = false;

    if (renderTarget.id != 0) {
        resourceExecutor->AddT<DestroyRenderTargetParams>(DestroyRenderTargetParams{ renderTarget })
            .RemoveAfterExecute().MarkProcess().Commit();
        renderTarget = {};
        destroyed = true;
    }
    if (colorTex.id != 0) {
        resourceExecutor->AddT<DestroyTextureParams>(DestroyTextureParams{ colorTex })
            .RemoveAfterExecute().MarkProcess().Commit();
        colorTex = {};
        destroyed = true;
    }
    if (depthTex.id != 0) {
        resourceExecutor->AddT<DestroyTextureParams>(DestroyTextureParams{ depthTex })
            .RemoveAfterExecute().MarkProcess().Commit();
        depthTex = {};
        destroyed = true;
    }

    if (destroyed) {
        rhi.Queue()->Execute();
    }

    width = 0;
    height = 0;
}

void WindowDraw::Clear(RenderContext3D* context) {
    if (!context) return;

    auto& rhi = RuntimeRHI::GetInstance();
    if (!rhi.IsInitialized()) return;

    auto* executors = static_cast<ExecutorsOwnerT<Renderer::Base::Backend>*>(rhi.Executors());
    auto* drawExecutor = executors->GetDrawExecutor();

    const RectRHI area{
        0.0f, 0.0f,
        static_cast<float>(width),
        static_cast<float>(height)
    };

    BeginRenderPassParams rp{};
    rp.target = renderTarget;
    rp.renderArea = area;
    rp.clearFlags = BeginRenderPassParams::ClearFlags{ true, true, true };
    rp.clearColorR = clearColor[0];
    rp.clearColorG = clearColor[1];
    rp.clearColorB = clearColor[2];
    rp.clearColorA = clearColor[3];
    rp.clearDepth = 1.0f;
    rp.clearStencil = 0;

    drawExecutor->AddT<BeginRenderPassParams>(std::move(rp))
        .RemoveAfterExecute().MarkProcess().Commit();

    drawExecutor->AddT<SetViewportParams>(SetViewportParams{ area, 0.0f, 1.0f })
        .RemoveAfterExecute().MarkProcess().Commit();

    drawExecutor->AddT<SetScissorParams>(SetScissorParams{ area })
        .RemoveAfterExecute().MarkProcess().Commit();

    rhi.Queue()->Execute();
}

void WindowDraw::Present() {
    auto& rhi = RuntimeRHI::GetInstance();
    if (!rhi.IsInitialized()) return;

    auto* executors = static_cast<ExecutorsOwnerT<Renderer::Base::Backend>*>(rhi.Executors());

    executors->GetDrawExecutor()->AddT<EndRenderPassParams>(EndRenderPassParams{})
        .RemoveAfterExecute().MarkProcess().Commit();

    SwapChainPresentParams spp{};
    spp.presentMode = PresentMode::FIFO;
    spp.renderTarget = renderTarget;

    executors->GetSwapChainExecutor()->AddT<SwapChainPresentParams>(std::move(spp))
        .RemoveAfterExecute().MarkProcess().Commit();

    rhi.Queue()->Execute();
}