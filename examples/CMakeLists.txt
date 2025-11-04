# SPDX-License-Identifier: MIT
# Copyright (c) 2024 image-filter contributors

cmake_minimum_required(VERSION 3.16)

project(imagefilter-examples)

# C++20 Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the imagefilter library
# If building as part of main project, imagefilter target already exists
# If building standalone, need to find it
if(NOT TARGET imagefilter)
  find_package(OpenCV REQUIRED COMPONENTS core imgcodecs imgproc)
  find_package(OpenMP)

  # Add parent library
  add_subdirectory(.. imagefilter-build)
endif()

# Example 1: Basic Filter
add_executable(example_basic_filter example_basic_filter.cpp)
target_link_libraries(example_basic_filter PRIVATE imagefilter)

# Example 2: Color Transform
add_executable(example_color_transform example_color_transform.cpp)
target_link_libraries(example_color_transform PRIVATE imagefilter)

# Example 3: Edge Detection
add_executable(example_edge_detection example_edge_detection.cpp)
target_link_libraries(example_edge_detection PRIVATE imagefilter)

# Example 4: Pipeline
add_executable(example_pipeline example_pipeline.cpp)
target_link_libraries(example_pipeline PRIVATE imagefilter)

# Example 5: Batch Processing
add_executable(example_batch_processing example_batch_processing.cpp)
target_link_libraries(example_batch_processing PRIVATE imagefilter)

# Example 6: Error Handling
add_executable(example_error_handling example_error_handling.cpp)
target_link_libraries(example_error_handling PRIVATE imagefilter)

# Optional: Install examples
install(TARGETS
  example_basic_filter
  example_color_transform
  example_edge_detection
  example_pipeline
  example_batch_processing
  example_error_handling
  DESTINATION bin/examples
)
