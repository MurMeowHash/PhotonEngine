add_library(RenderPipelineModule.Photon STATIC)

target_sources(RenderPipelineModule.Photon
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/PhotonRenderPipeline.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/OpaqueGeometryPassRendering.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/PassRenderingCommon.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/PhotonRenderPrimitives.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/SkyboxPassRendering.h
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/PhotonRenderPipeline.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/OpaqueGeometryPassRendering.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/PassRenderingCommon.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/SkyboxPassRendering.cpp
)

target_include_directories(RenderPipelineModule.Photon
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_link_libraries(RenderPipelineModule.Photon
        PUBLIC
        RenderPipelineModule.Core
        RenderCoreModule
        MathModule
        PRIVATE
        VulkanRHLModule
        ModuleBaseModule.Core
)

if(MSVC)
    target_compile_options(RenderPipelineModule.Photon PRIVATE /W4)
else()
    target_compile_options(RenderPipelineModule.Photon PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(RenderPipelineModule.Photon PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)
