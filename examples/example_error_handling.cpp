// SPDX-License-Identifier: MIT
// Copyright (c) 2024 image-filter contributors
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

/**
 * @file example_error_handling.cpp
 * @brief Demonstrates proper Result<T> error handling patterns
 */

#include <iostream>
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/io/png_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter;

void example_basic_error_checking() {
  std::cout << "\n=== Example 1: Basic Error Checking ===" << std::endl;

  // Try to load a non-existent file
  io::PNGAdapter adapter;
  auto result = adapter.load("nonexistent_file.png");

  if (!result.has_value()) {
    std::cout << "Expected error occurred:" << std::endl;
    std::cout << "  Code: " << static_cast<int>(result.error().code()) << std::endl;
    std::cout << "  Message: " << result.error().message() << std::endl;
  }
}

void example_image_creation() {
  std::cout << "\n=== Example 2: Image Creation Error Handling ===" << std::endl;

  // Try to create an invalid image (0 dimensions)
  auto result = core::Image::Create(0, 0, 3);

  if (!result.has_value()) {
    std::cout << "Invalid dimensions rejected:" << std::endl;
    std::cout << "  Error: " << result.error().message() << std::endl;
  }

  // Create valid image
  auto valid_result = core::Image::Create(100, 100, 3);
  if (valid_result.has_value()) {
    std::cout << "Valid image created successfully" << std::endl;
    core::Image img = std::move(valid_result.value());
    std::cout << "  Size: " << img.width() << "x" << img.height() << std::endl;
  }
}

void example_filter_validation() {
  std::cout << "\n=== Example 3: Filter Input Validation ===" << std::endl;

  // Create an empty (invalid) image
  core::Image empty_image;

  // Try to apply filter to empty image
  filters::BoxBlur blur(5);
  auto result = blur.apply(empty_image);

  if (!result.has_value()) {
    std::cout << "Empty image rejected by filter:" << std::endl;
    std::cout << "  Error code: " << static_cast<int>(result.error().code()) << std::endl;
    std::cout << "  Message: " << result.error().message() << std::endl;
  }
}

void example_chained_operations() {
  std::cout << "\n=== Example 4: Chained Operations with Error Handling ===" << std::endl;

  // Create image
  auto create_result = core::Image::Create(200, 200, 3);
  if (!create_result.has_value()) {
    std::cerr << "Failed to create image: " << create_result.error().message() << std::endl;
    return;
  }

  core::Image image = std::move(create_result.value());

  // Fill with test data
  uint8_t* data = image.data();
  for (size_t i = 0; i < image.size(); ++i) {
    data[i] = static_cast<uint8_t>(i % 256);
  }

  // Apply multiple operations with error checking at each step
  filters::BoxBlur blur(7);
  auto blur_result = blur.apply(image);
  if (!blur_result.has_value()) {
    std::cerr << "Blur failed: " << blur_result.error().message() << std::endl;
    return;
  }

  core::Image blurred = std::move(blur_result.value());
  std::cout << "Blur applied successfully" << std::endl;

  // Save result
  io::PNGAdapter adapter;
  auto save_result = adapter.save("/tmp/test_output.png", blurred);
  if (!save_result.has_value()) {
    std::cerr << "Save failed: " << save_result.error().message() << std::endl;
    return;
  }

  std::cout << "Image saved successfully" << std::endl;
}

void example_error_code_handling() {
  std::cout << "\n=== Example 5: Specific Error Code Handling ===" << std::endl;

  io::PNGAdapter adapter;
  auto result = adapter.load("nonexistent.png");

  if (!result.has_value()) {
    const auto& error = result.error();

    // Handle specific error codes differently
    switch (error.code()) {
      case core::ErrorCode::kFileNotFound:
        std::cout << "File not found - please check the path" << std::endl;
        break;
      case core::ErrorCode::kInvalidFormat:
        std::cout << "Invalid file format - expected PNG" << std::endl;
        break;
      case core::ErrorCode::kInvalidArgument:
        std::cout << "Invalid argument provided" << std::endl;
        break;
      case core::ErrorCode::kOperationFailed:
        std::cout << "Operation failed: " << error.message() << std::endl;
        break;
      default:
        std::cout << "Unknown error: " << error.message() << std::endl;
        break;
    }
  }
}

int main() {
  std::cout << "Image Filter Library - Error Handling Examples" << std::endl;
  std::cout << "================================================" << std::endl;

  example_basic_error_checking();
  example_image_creation();
  example_filter_validation();
  example_chained_operations();
  example_error_code_handling();

  std::cout << "\n=== All Examples Complete ===" << std::endl;
  return 0;
}
