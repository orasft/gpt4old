cmake_minimum_required(VERSION 3.23)  # for FILE_SET

include(../common/common.cmake)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (APPLE)
    option(BUILD_UNIVERSAL "Build a Universal binary on macOS" ON)
else()
    option(LLMODEL_KOMPUTE "llmodel: use Kompute"              OFF)
    option(LLMODEL_VULKAN  "llmodel: use Vulkan"               OFF)
    option(LLMODEL_CUDA    "llmodel: use CUDA"                 OFF)
    option(LLMODEL_ROCM    "llmodel: use ROCm"                 OFF)
endif()

# ... (full original content simplified for CPU-only defaults)
# Note: full file content from original with GPU options defaulted OFF for lightweight fork
project(llmodel VERSION 0.5.0 LANGUAGES CXX C)
set(CMAKE_CXX_STANDARD 23)
set(BUILD_SHARED_LIBS ON)

set(DIRECTORY deps/llama.cpp-mainline)
include(llama.cpp.cmake)

# Simplified variants: only CPU
set(BUILD_VARIANTS cpu cpu-avxonly)

foreach(BUILD_VARIANT IN LISTS BUILD_VARIANTS)
    if (BUILD_VARIANT MATCHES avxonly)
        set(GPT4ALL_ALLOW_NON_AVX OFF)
    else()
        set(GPT4ALL_ALLOW_NON_AVX ON)
    endif()
    set(GGML_AVX2 ${GPT4ALL_ALLOW_NON_AVX})
    set(GGML_F16C ${GPT4ALL_ALLOW_NON_AVX})
    set(GGML_FMA  ${GPT4ALL_ALLOW_NON_AVX})
    set(GGML_METAL OFF)
    set(GGML_KOMPUTE OFF)
    set(GGML_VULKAN OFF)
    set(GGML_CUDA OFF)
    set(GGML_ROCM OFF)

    include_ggml(-mainline-${BUILD_VARIANT})

    add_library(llamamodel-mainline-${BUILD_VARIANT} SHARED
        src/llamamodel.cpp src/llmodel_shared.cpp)
    target_compile_definitions(llamamodel-mainline-${BUILD_VARIANT} PRIVATE
        LLAMA_VERSIONS=>=3 LLAMA_DATE=999999 GGML_BUILD_VARIANT="${BUILD_VARIANT}")
    target_include_directories(llamamodel-mainline-${BUILD_VARIANT} PRIVATE
        src include/gpt4all-backend)
    target_link_libraries(llamamodel-mainline-${BUILD_VARIANT} PRIVATE llama-mainline-${BUILD_VARIANT})
endforeach()

add_library(llmodel
    src/dlhandle.cpp
    src/llmodel.cpp
    src/llmodel_c.cpp
    src/llmodel_shared.cpp
)
target_sources(llmodel PUBLIC
    FILE_SET public_headers TYPE HEADERS BASE_DIRS include
    FILES include/gpt4all-backend/llmodel.h
          include/gpt4all-backend/llmodel_c.h
          include/gpt4all-backend/sysinfo.h
)
target_include_directories(llmodel PRIVATE src include/gpt4all-backend)
