cmake_minimum_required(VERSION 3.14)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Minimal options for CPU-only
option(LLAMA_STATIC "llama: static link libraries" OFF)
option(LLAMA_NATIVE "llama: enable -march=native flag" OFF)
option(GGML_LLAMAFILE "ggml: use llamafile SGEMM" ON)
option(GGML_BLAS "ggml: use BLAS" OFF)
option(GGML_OPENMP "ggml: use OpenMP" ON)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

function(include_ggml SUFFIX)
    message(STATUS "Configuring ggml/llama target llama${SUFFIX} (CPU-only)")

    # Use the submodule sources
    set(LLAMA_SOURCES
        ${DIRECTORY}/src/llama.cpp
        ${DIRECTORY}/src/llama-vocab.cpp
        ${DIRECTORY}/src/llama-grammar.cpp
        ${DIRECTORY}/src/llama-sampling.cpp
        ${DIRECTORY}/src/unicode.cpp
        ${DIRECTORY}/src/unicode-data.cpp
        ${DIRECTORY}/ggml/src/ggml.c
        ${DIRECTORY}/ggml/src/ggml-alloc.c
        ${DIRECTORY}/ggml/src/ggml-backend.cpp
        ${DIRECTORY}/ggml/src/ggml-backend-reg.cpp
        ${DIRECTORY}/ggml/src/ggml-quants.c
        ${DIRECTORY}/ggml/src/ggml-cpu/ggml-cpu.c
        ${DIRECTORY}/ggml/src/ggml-cpu/ggml-cpu.cpp
        ${DIRECTORY}/ggml/src/ggml-cpu/ggml-cpu-impl.c
        ${DIRECTORY}/ggml/src/ggml-cpu/amx/amx.cpp
        ${DIRECTORY}/ggml/src/ggml-cpu/amx/mmq.cpp
    )

    if (GGML_LLAMAFILE)
        list(APPEND LLAMA_SOURCES ${DIRECTORY}/ggml/src/llamafile/sgemm.cpp)
    endif()

    add_library(llama${SUFFIX} SHARED ${LLAMA_SOURCES})

    target_include_directories(llama${SUFFIX} PUBLIC
        ${DIRECTORY}
        ${DIRECTORY}/include
        ${DIRECTORY}/ggml/include
        ${DIRECTORY}/ggml/src
        ${DIRECTORY}/ggml/src/ggml-cpu
    )

    target_link_libraries(llama${SUFFIX} PUBLIC Threads::Threads)

    target_compile_definitions(llama${SUFFIX} PRIVATE
        GGML_USE_LLAMAFILE
        GGML_SCHED_MAX_COPIES=4
        LLAMA_BUILD
        GGML_BUILD
    )

    if (MSVC)
        target_compile_options(llama${SUFFIX} PRIVATE /W1 /bigobj)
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
