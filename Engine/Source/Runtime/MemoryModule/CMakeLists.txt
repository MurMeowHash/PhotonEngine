add_library(MemoryModule STATIC)

target_sources(MemoryModule
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Allocator.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/HostMemory.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/MemoryOperationsCommon.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/MemoryRange.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/MemoryPage.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Memory.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/MemoryChunk.h
            ${CMAKE_CURRENT_SOURCE_DIR}/Public/Configurations/MemoryAllocationConfiguration.h
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/Allocator.cpp
            ${CMAKE_CURRENT_SOURCE_DIR}/Private/HostMemory.cpp
)

target_include_directories(MemoryModule
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Public
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_link_libraries(MemoryModule
        PUBLIC
        MathModule
        FactoryModule
)

if(MSVC)
    target_compile_options(MemoryModule PRIVATE /W4)
else()
    target_compile_options(MemoryModule PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(MemoryModule PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)
