# SPDX-License-Identifier: MIT
# Copyright (c) 2024 image-filter contributors

cmake_minimum_required(VERSION 3.16)

project(image-filter
  VERSION 0.1.0
  DESCRIPTION "C++ library providing image transformation capabilities"
  LANGUAGES CXX
)

# C++20 Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enforce minimum compiler versions for C++20 support
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS "10.0")
    message(FATAL_ERROR
      "GCC version must be at least 10.0 for full C++20 support.\n"
      "Current version: ${CMAKE_CXX_COMPILER_VERSION}\n"
      "Please upgrade your compiler or use Clang 12+.")
  endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS "12.0")
    message(FATAL_ERROR
      "Clang version must be at least 12.0 for full C++20 support.\n"
      "Current version: ${CMAKE_CXX_COMPILER_VERSION}\n"
      "Please upgrade your compiler or use GCC 10+.")
  endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS "19.29")
    message(FATAL_ERROR
      "MSVC version must be at least 19.29 (VS 2019 16.11) for C++20 support.\n"
      "Current version: ${CMAKE_CXX_COMPILER_VERSION}")
  endif()
else()
  message(WARNING
    "Unknown compiler: ${CMAKE_CXX_COMPILER_ID}. "
    "C++20 support verification skipped. "
    "Ensure your compiler supports C++20.")
endif()

# Configure version header
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/library/include/imagefilter/core/version.hpp.in"
  "${CMAKE_CURRENT_BINARY_DIR}/imagefilter/core/version.hpp"
  @ONLY
)

# Enable testing
enable_testing()

# Coverage support
option(ENABLE_COVERAGE "Enable code coverage" OFF)
if(ENABLE_COVERAGE)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage -fprofile-arcs -ftest-coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    message(STATUS "Code coverage enabled")
  endif()
endif()

# Catch2 for testing - fetch from GitHub
include(FetchContent)

FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.5.2
)

FetchContent_Declare(
  FakeIt
  GIT_REPOSITORY https://github.com/eranpeer/FakeIt.git
  GIT_TAG 2.4.1
)

FetchContent_MakeAvailable(Catch2 FakeIt)

# Find OpenCV
find_package(OpenCV REQUIRED COMPONENTS core imgcodecs imgproc)

# Find OpenMP for parallelization
find_package(OpenMP)

# Library Target
add_library(imagefilter
  library/source/core/version.cpp
  library/source/core/image.cpp
  library/src/core/pipeline.cpp
  library/source/io/png_adapter.cpp
  library/source/io/jpeg_adapter.cpp
  library/source/io/bmp_adapter.cpp
  library/source/io/raw_adapter.cpp
  library/source/io/color_converter.cpp
  library/src/filters/box_blur.cpp
  library/src/filters/sharpen.cpp
  library/src/filters/edge_detection.cpp
  library/src/filters/grayscale.cpp
  library/src/filters/sepia.cpp
  library/src/filters/brightness_contrast.cpp
  library/src/filters/gaussian_blur.cpp
  library/src/filters/median.cpp
  library/src/filters/sobel.cpp
  library/src/filters/canny.cpp
  library/src/filters/erosion.cpp
  library/src/filters/dilation.cpp
  library/src/filters/opening.cpp
  library/src/filters/closing.cpp
  library/src/utils/simd.cpp
  library/src/utils/memory_pool.cpp
  library/src/utils/tiling.cpp
)

# Compiler Warnings
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  target_compile_options(imagefilter PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wold-style-cast
  )
endif()

# Enable SSE2 support for SIMD operations
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  # Check if SSE2 is supported
  include(CheckCXXCompilerFlag)
  check_cxx_compiler_flag("-msse2" COMPILER_SUPPORTS_SSE2)
  if(COMPILER_SUPPORTS_SSE2)
    target_compile_options(imagefilter PRIVATE -msse2)
    message(STATUS "SSE2 support enabled")
  else()
    message(STATUS "SSE2 not supported - using scalar fallback")
  endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  # MSVC enables SSE2 by default on x64
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(STATUS "SSE2 support enabled (MSVC x64)")
  endif()
endif()

# Include Directories
target_include_directories(imagefilter
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/library/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/library/source
)

# Link OpenCV
target_link_libraries(imagefilter
  PUBLIC
    opencv_core
    opencv_imgcodecs
    opencv_imgproc
)

# Link OpenMP if available
if(OpenMP_CXX_FOUND)
  target_link_libraries(imagefilter PUBLIC OpenMP::OpenMP_CXX)
  message(STATUS "OpenMP support enabled")
else()
  message(STATUS "OpenMP not found - parallel processing disabled")
endif()

# Alias for convenient usage
add_library(imagefilter::imagefilter ALIAS imagefilter)

# Testing
add_executable(test_result
  test/unit/core/result.cpp
)

target_link_libraries(test_result
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_result
  COMMAND test_result
)

add_executable(test_image
  test/unit/core/image.cpp
)

target_link_libraries(test_image
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_image
  COMMAND test_image
)

add_executable(test_ifilter
  test/unit/core/ifilter.cpp
)

target_link_libraries(test_ifilter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_ifilter
  COMMAND test_ifilter
)

add_executable(test_pipeline
  test/unit/core/pipeline_test.cpp
)

target_link_libraries(test_pipeline
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_pipeline
  COMMAND test_pipeline
)

add_executable(test_batch_processing
  test/unit/core/batch_processing_test.cpp
)

target_link_libraries(test_batch_processing
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_batch_processing
  COMMAND test_batch_processing
)

add_executable(benchmark_batch_processing
  test/benchmark/batch_processing_benchmark.cpp
)

target_link_libraries(benchmark_batch_processing
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_pipeline_integration
  test/integration/pipeline_integration_test.cpp
)

target_link_libraries(test_pipeline_integration
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_pipeline_integration
  COMMAND test_pipeline_integration
)

add_executable(test_format_adapter
  test/unit/io/format_adapter.cpp
)

target_link_libraries(test_format_adapter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_format_adapter
  COMMAND test_format_adapter
)

add_executable(test_png_adapter
  test/unit/io/png_adapter.cpp
)

target_link_libraries(test_png_adapter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_png_adapter
  COMMAND test_png_adapter
)

add_executable(test_jpeg_adapter
  test/unit/io/jpeg_adapter.cpp
)

target_link_libraries(test_jpeg_adapter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_jpeg_adapter
  COMMAND test_jpeg_adapter
)

add_executable(test_bmp_adapter
  test/unit/io/bmp_adapter.cpp
)

target_link_libraries(test_bmp_adapter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_bmp_adapter
  COMMAND test_bmp_adapter
)

add_executable(test_raw_adapter
  test/unit/io/raw_adapter.cpp
)

target_link_libraries(test_raw_adapter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_raw_adapter
  COMMAND test_raw_adapter
)

add_executable(test_color_converter
  test/unit/io/color_converter.cpp
)

target_link_libraries(test_color_converter
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_color_converter
  COMMAND test_color_converter
)

add_executable(test_box_blur
  test/unit/filters/box_blur_test.cpp
)

target_link_libraries(test_box_blur
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_box_blur
  COMMAND test_box_blur
)

add_executable(test_sharpen
  test/unit/filters/sharpen_test.cpp
)

target_link_libraries(test_sharpen
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_sharpen
  COMMAND test_sharpen
)

add_executable(test_edge_detection
  test/unit/filters/edge_detection_test.cpp
)

target_link_libraries(test_edge_detection
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_edge_detection
  COMMAND test_edge_detection
)

add_executable(test_grayscale
  test/unit/filters/grayscale_test.cpp
)

target_link_libraries(test_grayscale
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_grayscale
  COMMAND test_grayscale
)

add_executable(test_sepia
  test/unit/filters/sepia_test.cpp
)

target_link_libraries(test_sepia
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_sepia
  COMMAND test_sepia
)

add_executable(test_brightness_contrast
  test/unit/filters/brightness_contrast_test.cpp
)

target_link_libraries(test_brightness_contrast
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_brightness_contrast
  COMMAND test_brightness_contrast
)

add_executable(test_simd
  test/unit/utils/simd_test.cpp
)

target_link_libraries(test_simd
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_simd
  COMMAND test_simd
)

add_executable(benchmark_simd
  test/benchmark/simd_benchmark.cpp
)

target_link_libraries(benchmark_simd
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_memory_pool
  test/unit/utils/memory_pool_test.cpp
)

target_link_libraries(test_memory_pool
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_memory_pool
  COMMAND test_memory_pool
)

add_executable(benchmark_memory_pool
  test/benchmark/memory_pool_benchmark.cpp
)

target_link_libraries(benchmark_memory_pool
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(benchmark_box_blur_simd
  test/benchmark/box_blur_simd_benchmark.cpp
)

target_link_libraries(benchmark_box_blur_simd
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_tiling
  test/unit/utils/tiling_test.cpp
)

target_link_libraries(test_tiling
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_tiling
  COMMAND test_tiling
)

add_executable(test_gaussian_blur
  test/unit/filters/gaussian_blur_test.cpp
)

target_link_libraries(test_gaussian_blur
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_gaussian_blur
  COMMAND test_gaussian_blur
)

add_executable(benchmark_gaussian_blur
  test/benchmark/gaussian_blur_benchmark.cpp
)

target_link_libraries(benchmark_gaussian_blur
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_median
  test/unit/filters/median_test.cpp
)

target_link_libraries(test_median
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_median
  COMMAND test_median
)

add_executable(benchmark_median
  test/benchmark/median_benchmark.cpp
)

target_link_libraries(benchmark_median
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_sobel
  test/unit/filters/sobel_test.cpp
)

target_link_libraries(test_sobel
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_sobel
  COMMAND test_sobel
)

add_executable(benchmark_sobel
  test/benchmark/sobel_benchmark.cpp
)

target_link_libraries(benchmark_sobel
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_canny
  test/unit/filters/canny_test.cpp
)

target_link_libraries(test_canny
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_canny
  COMMAND test_canny
)

add_executable(benchmark_canny
  test/benchmark/canny_benchmark.cpp
)

target_link_libraries(benchmark_canny
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_erosion
  test/unit/filters/erosion_test.cpp
)

target_link_libraries(test_erosion
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_erosion
  COMMAND test_erosion
)

add_executable(benchmark_erosion
  test/benchmark/erosion_benchmark.cpp
)

target_link_libraries(benchmark_erosion
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_dilation
  test/unit/filters/dilation_test.cpp
)

target_link_libraries(test_dilation
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_dilation
  COMMAND test_dilation
)

add_executable(benchmark_dilation
  test/benchmark/dilation_benchmark.cpp
)

target_link_libraries(benchmark_dilation
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_opening
  test/unit/filters/opening_test.cpp
)

target_link_libraries(test_opening
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_opening
  COMMAND test_opening
)

add_executable(benchmark_opening
  test/benchmark/opening_benchmark.cpp
)

target_link_libraries(benchmark_opening
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_closing
  test/unit/filters/closing_test.cpp
)

target_link_libraries(test_closing
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_closing
  COMMAND test_closing
)

add_executable(benchmark_closing
  test/benchmark/closing_benchmark.cpp
)

target_link_libraries(benchmark_closing
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(benchmark_comprehensive
  test/benchmark/comprehensive_benchmark.cpp
)

target_link_libraries(benchmark_comprehensive
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_executable(test_full_pipeline_integration
  test/integration/full_pipeline_integration_test.cpp
)

target_link_libraries(test_full_pipeline_integration
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_full_pipeline_integration
  COMMAND test_full_pipeline_integration
)

add_executable(test_memory_stress
  test/stress/memory_stress_test.cpp
)

target_link_libraries(test_memory_stress
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_memory_stress
  COMMAND test_memory_stress
)

add_executable(test_thread_safety
  test/thread_safety/thread_safety_test.cpp
)

target_link_libraries(test_thread_safety
  PRIVATE
    imagefilter
    Catch2::Catch2WithMain
)

add_test(
  NAME test_thread_safety
  COMMAND test_thread_safety
)

# Documentation
find_package(Doxygen)
if(DOXYGEN_FOUND)
  add_custom_target(docs
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating API documentation with Doxygen"
    VERBATIM
  )
  message(STATUS "Doxygen found - 'docs' target available")
else()
  message(STATUS "Doxygen not found - 'docs' target not available")
endif()

# Installation
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Set default install prefix if not specified
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX "/usr/local" CACHE PATH "Installation prefix" FORCE)
endif()

# Install library target
install(TARGETS imagefilter
  EXPORT imagefilter-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install public headers (excluding version.hpp template)
install(DIRECTORY library/include/
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  FILES_MATCHING PATTERN "*.hpp"
  PATTERN "version.hpp" EXCLUDE
  PATTERN "*.in" EXCLUDE
)

# Install generated version header
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/imagefilter/core/version.hpp"
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/imagefilter/core
)

# Install LICENSE and README files
install(FILES LICENSE README.md
  DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

# Configure RPATH for shared libraries
set_target_properties(imagefilter PROPERTIES
  INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}"
  INSTALL_RPATH_USE_LINK_PATH TRUE
)

# Export targets
install(EXPORT imagefilter-targets
  FILE imagefilter-targets.cmake
  NAMESPACE imagefilter::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/imagefilter
)

# Create package config file
configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/imagefilter-config.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/imagefilter-config.cmake"
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/imagefilter
)

# Create package version file
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/imagefilter-config-version.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)

# Install package config files
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/imagefilter-config.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/imagefilter-config-version.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/imagefilter
)
