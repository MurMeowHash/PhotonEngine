add_library(RenderPipelineModule.Core STATIC)

target_sources(RenderPipelineModule.Core
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/IRenderPipeline.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderSceneInput.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderSceneTargets.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderTargetPool.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Configurations/RenderTargetConfiguration.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderPipelineCoreModule.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderingCommands/RenderGeometryProcessing.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/ScreenPassRendering.h
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderSceneTargets.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderTargetPool.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderPipelineCoreModule.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderingCommands/RenderGeometryProcessing.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/ScreenPassRendering.cpp
)

target_include_directories(RenderPipelineModule.Core
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_link_libraries(RenderPipelineModule.Core
        PUBLIC
        RenderCoreModule
        CoreModule
        MemoryModule
        VulkanRHLModule
        ModuleBaseModule.Core
        MathModule
        PRIVATE
)

if(MSVC)
    target_compile_options(RenderPipelineModule.Core PRIVATE /W4)
else()
    target_compile_options(RenderPipelineModule.Core PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(RenderPipelineModule.Core PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)
