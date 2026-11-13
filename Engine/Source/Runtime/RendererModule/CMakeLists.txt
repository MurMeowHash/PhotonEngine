add_library(RendererModule STATIC)

target_sources(RendererModule
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/IRenderer.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/ForwardRenderer.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RendererGlobals.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RendererFactory.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderData/RenderTarget.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderData/RenderSceneInput.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Configurations/RenderConfiguration.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Shaders/SkyboxPassShader.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Shaders/ScreenPassShader.h
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/ForwardRenderer.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RendererFactory.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderData/RenderTarget.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Shaders/SkyboxPassShader.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Shaders/ScreenPassShader.cpp
)

target_include_directories(RendererModule
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_link_libraries(RendererModule
        PUBLIC
        glm
        PRIVATE
        CoreModule
        VulkanRHLModule
        DebugModule
        ModuleBaseModule.Core
)

if(MSVC)
    target_compile_options(RendererModule PRIVATE /W4)
else()
    target_compile_options(RendererModule PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(RendererModule PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)
