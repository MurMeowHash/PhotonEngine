add_library(RenderCoreModule STATIC)

target_sources(RenderCoreModule
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderTarget.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderScene.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderObject.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderMesh.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderMaterial.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderCommon.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderCoreModule.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderCoreCommon.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderView.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderShaderResource.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Proxy/RenderEnvironment.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderTargetPool.h
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderScene.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderObject.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderMesh.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderMaterial.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderCoreModule.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderView.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderShaderResource.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Proxy/RenderEnvironment.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/RenderTargetPool.cpp
)

target_include_directories(RenderCoreModule
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_link_libraries(RenderCoreModule
        PUBLIC
        glm
        VulkanRHLModule
        FactoryModule
        CoreModule
        ModuleBaseModule.Core
        PRIVATE
)

if(MSVC)
    target_compile_options(RenderCoreModule PRIVATE /W4)
else()
    target_compile_options(RenderCoreModule PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(RenderCoreModule PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)
