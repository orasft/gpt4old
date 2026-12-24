cmake_minimum_required(VERSION 3.23)  # for FILE_SET

include(../common/common.cmake)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# CPU-only fork: all GPU backends disabled by default
option(LLMODEL_KOMPUTE "llmodel: use Kompute" OFF)
option(LLMODEL_VULKAN  "llmodel: use Vulkan"  OFF)
option(LLMODEL_CUDA    "llmodel: use CUDA"    OFF)
option(LLMODEL_ROCM    "llmodel: use ROCm"    OFF)

# Include the binary directory for the generated header file
include_directories("${CMAKE_CURRENT_BINARY_DIR}")

set(LLMODEL_VERSION_MAJOR 0)
set(LLMODEL_VERSION_MINOR 5)
set(LLMODEL_VERSION_PATCH 0)
set(LLMODEL_VERSION "${LLMODEL_VERSION_MAJOR}.${LLMODEL_VERSION_MINOR}.${LLMODEL_VERSION_PATCH}")
project(llmodel VERSION ${LLMODEL_VERSION} LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
set(BUILD_SHARED_LIBS ON)

# Check for IPO support
include(CheckIPOSupported)
check_ipo_supported(RESULT IPO_SUPPORTED OUTPUT IPO_ERROR)
if (NOT IPO_SUPPORTED)
    message(WARNING "Interprocedural optimization is not supported by your toolchain! This will lead to bigger file sizes and worse performance: ${IPO_ERROR}")
else()
    message(STATUS "Interprocedural optimization support detected")
endif()

set(DIRECTORY deps/llama.cpp-mainline)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/llama.cpp.cmake")
    include(llama.cpp.cmake)
endif()

# Only CPU variants for lightweight fork
set(BUILD_VARIANTS cpu cpu-avxonly)

# Go through each build variant (only if llama sources exist)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${DIRECTORY}/src/llama.cpp")
    foreach(BUILD_VARIANT IN LISTS BUILD_VARIANTS)
        if (BUILD_VARIANT MATCHES avxonly)
            set(GPT4ALL_ALLOW_NON_AVX OFF)
        else()
            set(GPT4ALL_ALLOW_NON_AVX ON)
        endif()
        set(GGML_AVX2 ${GPT4ALL_ALLOW_NON_AVX})
        set(GGML_F16C ${GPT4ALL_ALLOW_NON_AVX})
        set(GGML_FMA  ${GPT4ALL_ALLOW_NON_AVX})

        set(GGML_METAL   OFF)
        set(GGML_KOMPUTE OFF)
        set(GGML_VULKAN  OFF)
        set(GGML_CUDA    OFF)
        set(GGML_ROCM    OFF)

        if (COMMAND include_ggml)
            include_ggml(-mainline-${BUILD_VARIANT})
        endif()

        if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/llamamodel.cpp")
            function(prepare_target TARGET_NAME BASE_LIB)
                set(TARGET_NAME ${TARGET_NAME}-${BUILD_VARIANT})
                message(STATUS "Configuring model implementation target ${TARGET_NAME}")
                target_link_libraries(${TARGET_NAME} PRIVATE ${BASE_LIB}-${BUILD_VARIANT})
                target_compile_definitions(${TARGET_NAME} PRIVATE GGML_BUILD_VARIANT="${BUILD_VARIANT}")
            endfunction()

            add_library(llamamodel-mainline-${BUILD_VARIANT} SHARED
                src/llamamodel.cpp src/llmodel_shared.cpp)
            gpt4all_add_warning_options(llamamodel-mainline-${BUILD_VARIANT})
            target_compile_definitions(llamamodel-mainline-${BUILD_VARIANT} PRIVATE
                LLAMA_VERSIONS=>=3 LLAMA_DATE=999999)
            target_include_directories(llamamodel-mainline-${BUILD_VARIANT} PRIVATE
                src include/gpt4all-backend)
            prepare_target(llamamodel-mainline llama-mainline)
        endif()
    endforeach()
else()
    message(STATUS "llama.cpp sources not found — skipping model implementations")
endif()

add_library(llmodel
    src/dlhandle.cpp
    src/llmodel.cpp
    src/llmodel_c.cpp
    src/llmodel_shared.cpp
)
gpt4all_add_warning_options(llmodel)
target_sources(llmodel PUBLIC
    FILE_SET public_headers TYPE HEADERS BASE_DIRS include
    FILES include/gpt4all-backend/llmodel.h
          include/gpt4all-backend/llmodel_c.h
          include/gpt4all-backend/sysinfo.h
)
target_compile_definitions(llmodel PRIVATE LIB_FILE_EXT="${CMAKE_SHARED_LIBRARY_SUFFIX}")
target_include_directories(llmodel PRIVATE src include/gpt4all-backend)

set_target_properties(llmodel PROPERTIES
                              VERSION ${PROJECT_VERSION}
                              SOVERSION ${PROJECT_VERSION_MAJOR})

set(COMPONENT_NAME_MAIN ${PROJECT_NAME})
set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
