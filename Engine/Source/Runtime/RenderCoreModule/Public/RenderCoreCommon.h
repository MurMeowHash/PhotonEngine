#pragma once

#include "ModuleGlobals.h"
#include "VulkanRHLModule.h"

#define GET_DYNAMIC_RHL() ::Photon::Module::g_activeModuleSequence->ResolveModule<VulkanRHLModule>()->GetVulkanDynamicRHL()
#define GET_COMMAND_BUFFER_IMMEDIATE() ::Photon::Module::g_activeModuleSequence->ResolveModule<VulkanRHLModule>()->GetCommandBufferImmediate()
#define GET_VULKAN_RHL_MODULE() ::Photon::Module::g_activeModuleSequence->ResolveModule<VulkanRHLModule>()