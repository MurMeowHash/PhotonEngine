add_library(RenderPipelineModule.Core INTERFACE)

target_sources(RenderPipelineModule.Core
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/IRenderPipeline.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/RenderSceneInput.h
)

target_include_directories(RenderPipelineModule.Core
        INTERFACE
            ${CMAKE_CURRENT_SOURCE_DIR}/Public
)

target_link_libraries(RenderPipelineModule.Core
        INTERFACE
        RenderCoreModule
)

if(MSVC)
    target_compile_options(RenderPipelineModule.Core INTERFACE /W4)
else()
    target_compile_options(RenderPipelineModule.Core INTERFACE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(RenderPipelineModule.Core PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)
