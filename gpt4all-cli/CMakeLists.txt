cmake_minimum_required(VERSION 3.14)
project(gpt4old-cli LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(LLAMA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../gpt4all-backend/deps/llama.cpp-mainline")

if(NOT EXISTS "${LLAMA_DIR}/src/llama.cpp")
    message(FATAL_ERROR "llama.cpp not found at ${LLAMA_DIR}")
endif()

option(GGML_OPENMP "Enable OpenMP" ON)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

file(GLOB GGML_SOURCES
    "${LLAMA_DIR}/ggml/src/*.c"
    "${LLAMA_DIR}/ggml/src/*.cpp"
    "${LLAMA_DIR}/ggml/src/ggml-cpu/*.c"
    "${LLAMA_DIR}/ggml/src/ggml-cpu/*.cpp"
    "${LLAMA_DIR}/ggml/src/ggml-cpu/arch/x86/*.c"
    "${LLAMA_DIR}/ggml/src/ggml-cpu/arch/x86/*.cpp"
    "${LLAMA_DIR}/ggml/src/ggml-cpu/tiled/*.c"
    "${LLAMA_DIR}/ggml/src/ggml-cpu/tiled/*.cpp"
    "${LLAMA_DIR}/ggml/src/llamafile/*.cpp"
)
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-metal/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-cuda/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-vulkan/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-kompute/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-blas/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-rpc/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-sycl/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-cann/.*")
list(FILTER GGML_SOURCES EXCLUDE REGEX ".*/ggml-hexagon/.*")

file(GLOB LLAMA_SOURCES
    "${LLAMA_DIR}/src/*.cpp"
    "${LLAMA_DIR}/src/*.c"
    "${LLAMA_DIR}/src/models/*.cpp"
    "${LLAMA_DIR}/src/models/*.c"
)
list(FILTER LLAMA_SOURCES EXCLUDE REGEX ".*/models/(moshi|zonos3|pockettts|kokoro|tiny_voca|qwen3tts)\\.cpp$")

set(GGML_VERSION "1.0.0")
set(GGML_VERSION_MAJOR 1)
set(GGML_VERSION_MINOR 0)
set(GGML_VERSION_PATCH 0)
set(GGML_BUILD_COMMIT "gpt4old")
configure_file("${LLAMA_DIR}/ggml/src/ggml-version.h.in" "${CMAKE_CURRENT_BINARY_DIR}/ggml-version.h" @ONLY)
set(LLAMA_VERSION "1.0.0")
set(LLAMA_BUILD_COMMIT "gpt4old")
configure_file("${LLAMA_DIR}/src/llama-version.h.in" "${CMAKE_CURRENT_BINARY_DIR}/llama-version.h" @ONLY)

add_library(llama STATIC ${GGML_SOURCES} ${LLAMA_SOURCES})
target_include_directories(llama PUBLIC
    "${LLAMA_DIR}"
    "${LLAMA_DIR}/include"
    "${LLAMA_DIR}/ggml/include"
    "${LLAMA_DIR}/ggml/src"
    "${LLAMA_DIR}/ggml/src/ggml-cpu"
    "${LLAMA_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}"
)
target_link_libraries(llama PUBLIC Threads::Threads)
target_compile_definitions(llama PUBLIC GGML_USE_CPU LLAMA_BUILD GGML_BUILD)
if(UNIX AND NOT APPLE)
    target_compile_definitions(llama PUBLIC _GNU_SOURCE)
endif()

if(GGML_OPENMP)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(llama PUBLIC OpenMP::OpenMP_CXX)
        target_compile_definitions(llama PUBLIC GGML_USE_OPENMP)
    endif()
endif()

if(MSVC)
    target_compile_options(llama PRIVATE /W1 /bigobj /utf-8)
    target_compile_definitions(llama PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(llama PRIVATE -w)
endif()

add_executable(gpt4old-cli src/main.cpp)
target_link_libraries(gpt4old-cli PRIVATE llama)
target_include_directories(gpt4old-cli PRIVATE src)
if(WIN32)
    target_link_libraries(gpt4old-cli PRIVATE ws2_32)
endif()
if(MSVC)
    target_compile_options(gpt4old-cli PRIVATE /W1 /utf-8)
else()
    target_compile_options(gpt4old-cli PRIVATE -w)
endif()
