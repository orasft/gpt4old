cmake_minimum_required(VERSION 3.14)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

option(LLAMA_STATIC "llama: static link libraries" OFF)
option(LLAMA_NATIVE "llama: enable -march=native flag" OFF)
option(GGML_LLAMAFILE "ggml: use llamafile SGEMM" ON)
option(GGML_BLAS "ggml: use BLAS" OFF)
option(GGML_OPENMP "ggml: use OpenMP" ON)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

function(include_ggml SUFFIX)
    message(STATUS "Configuring ggml/llama target llama${SUFFIX} (CPU-only)")

    # Collect only CPU-relevant sources (exclude model-specific implementations)
    file(GLOB_RECURSE LLAMA_SOURCES
        "${DIRECTORY}/src/*.cpp"
        "${DIRECTORY}/src/*.c"
        "${DIRECTORY}/ggml/src/ggml.c"
        "${DIRECTORY}/ggml/src/ggml-alloc.c"
        "${DIRECTORY}/ggml/src/ggml-backend.cpp"
        "${DIRECTORY}/ggml/src/ggml-backend-reg.cpp"
        "${DIRECTORY}/ggml/src/ggml-quants.c"
        "${DIRECTORY}/ggml/src/ggml-cpu/*.c"
        "${DIRECTORY}/ggml/src/ggml-cpu/*.cpp"
        "${DIRECTORY}/ggml/src/llamafile/*.cpp"
    )

    # Explicitly exclude non-CPU backends, experimental, and model implementations
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-cuda/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-vulkan/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-kompute/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-metal/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-hexagon/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-blas/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-rpc/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-sycl/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-opencl/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-cann/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-musa/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-zdnn/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/ggml-webgpu/.*")
    list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/src/models/.*")

    if (NOT LLAMA_SOURCES)
        message(WARNING "No llama.cpp CPU sources found under ${DIRECTORY}")
        return()
    endif()

    add_library(llama${SUFFIX} SHARED ${LLAMA_SOURCES})

    # Generate ggml-version.h (required by modern llama.cpp)
    set(GGML_VERSION "1.0.0")
    set(GGML_VERSION_MAJOR 1)
    set(GGML_VERSION_MINOR 0)
    set(GGML_VERSION_PATCH 0)
    set(GGML_BUILD_COMMIT "gpt4old")

    configure_file(
        "${DIRECTORY}/ggml/src/ggml-version.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/ggml-version.h"
        @ONLY
    )

    target_include_directories(llama${SUFFIX} PUBLIC
        ${DIRECTORY}
        ${DIRECTORY}/include
        ${DIRECTORY}/ggml/include
        ${DIRECTORY}/ggml/src
        ${DIRECTORY}/ggml/src/ggml-cpu
        ${CMAKE_CURRENT_BINARY_DIR}
    )

    target_link_libraries(llama${SUFFIX} PUBLIC Threads::Threads)

    target_compile_definitions(llama${SUFFIX} PRIVATE
        GGML_USE_LLAMAFILE
        GGML_SCHED_MAX_COPIES=4
        LLAMA_BUILD
        GGML_BUILD
        GGML_USE_CPU
    )

    if (MSVC)
        target_compile_options(llama${SUFFIX} PRIVATE /W1 /bigobj /utf-8 /std:c11)
        target_compile_definitions(llama${SUFFIX} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(llama${SUFFIX} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if (GGML_OPENMP)
        find_package(OpenMP)
        if (OpenMP_CXX_FOUND)
            target_link_libraries(llama${SUFFIX} PUBLIC OpenMP::OpenMP_CXX)
            target_compile_definitions(llama${SUFFIX} PRIVATE GGML_USE_OPENMP)
        endif()
    endif()

    set_target_properties(llama${SUFFIX} PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endfunction()
