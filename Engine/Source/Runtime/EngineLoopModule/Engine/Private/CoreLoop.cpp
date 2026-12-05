#include "../Public/CoreLoop.h"
#include "ModuleSequence.h"
#include "EngineModuleGlobals.h"
#include "ModuleGlobals.h"
#include "RenderTargetPool.h"
#include "VulkanRHLModule.h"
#include "WindowModule.h"

using Photon::Module::g_activeModuleSequence;

bool CoreLoop::Initialize() {
    g_activeModuleSequence = new ModuleSequence(Photon::Module::g_prioritizedModuleSequence);

    while (g_activeModuleSequence->HasNextStartUpModule()) {
        ModuleBase* module = g_activeModuleSequence->GetNextStartUpModule();
        Photon::Result result = module->StartUp();
        if (result != Photon::Result::Success)
            return false;
    }

    EngineModule* engineModule;
    if (!g_activeModuleSequence->TryResolveModule(engineModule))
        return false;

    m_engine = engineModule->GetEngineFactory()->CreateEngine();
    Photon::Result engineInitializeResult = m_engine->Initialize();
    if (engineInitializeResult != Photon::Result::Success)
        return false;

    m_vulkanRHLModule = g_activeModuleSequence->ResolveModule<VulkanRHLModule>();
    m_windowModule = g_activeModuleSequence->ResolveModule<WindowModule>();

    return true;
}

bool CoreLoop::Tick() {
    m_windowModule->GetWindowEventDispatcher()->DispatchEvents();
    m_vulkanRHLModule->GetVulkanDynamicRHL()->Tick();
    Photon::Result engineTickResult = m_engine->Tick();
    if (engineTickResult != Photon::Result::Success)
        return false;

    RenderPipeline::g_renderTargetPool->Stamp(); // TODO: needs to tick in module related system not in core loop

    return true;
}

bool CoreLoop::Exit() {
    Photon::Result engineExitResult = m_engine->Exit();
    delete m_engine;

    while (g_activeModuleSequence->HasNextTerminateModule()) {
        ModuleBase* module = g_activeModuleSequence->GetNextTerminateModule();
        module->Terminate();
    }

    delete g_activeModuleSequence;
    g_activeModuleSequence = nullptr;
    return true;
}