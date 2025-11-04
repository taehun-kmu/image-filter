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
 * @file example_edge_detection.cpp
 * @brief Demonstrates edge detection using Sobel and Canny filters
 */

#include <iostream>
#include "imagefilter/filters/sobel.hpp"
#include "imagefilter/filters/canny.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/io/png_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter;

int main(int argc, char* argv[]) {
  if (argc != 4) {
    std::cerr << "Usage: " << argv[0] << " <input.png> <output_sobel.png> <output_canny.png>\n";
    return 1;
  }

  const char* input_path = argv[1];
  const char* sobel_path = argv[2];
  const char* canny_path = argv[3];

  // Load input image
  std::cout << "Loading image: " << input_path << std::endl;
  io::PNGAdapter adapter;
  auto load_result = adapter.load(input_path);

  if (!load_result.has_value()) {
    std::cerr << "Failed to load image: " << load_result.error().message() << std::endl;
    return 1;
  }

  core::Image image = std::move(load_result.value());
  std::cout << "Image loaded: " << image.width() << "x" << image.height() << std::endl;

  // Convert to grayscale first (edge detection works better on grayscale)
  std::cout << "Converting to grayscale..." << std::endl;
  filters::Grayscale gray_filter;
  auto gray_result = gray_filter.apply(image);

  if (!gray_result.has_value()) {
    std::cerr << "Failed to convert to grayscale: " << gray_result.error().message() << std::endl;
    return 1;
  }

  core::Image gray_image = std::move(gray_result.value());

  // Apply Sobel edge detection
  std::cout << "Applying Sobel edge detection..." << std::endl;
  filters::Sobel sobel_filter;
  auto sobel_result = sobel_filter.apply(gray_image);

  if (!sobel_result.has_value()) {
    std::cerr << "Failed to apply Sobel: " << sobel_result.error().message() << std::endl;
    return 1;
  }

  core::Image sobel_image = std::move(sobel_result.value());

  // Save Sobel result
  std::cout << "Saving Sobel result: " << sobel_path << std::endl;
  auto save_sobel = adapter.save(sobel_path, sobel_image);
  if (!save_sobel.has_value()) {
    std::cerr << "Failed to save Sobel result: " << save_sobel.error().message() << std::endl;
    return 1;
  }

  // Apply Canny edge detection
  std::cout << "Applying Canny edge detection (thresholds: 50, 150)..." << std::endl;
  filters::Canny canny_filter(50, 150);
  auto canny_result = canny_filter.apply(gray_image);

  if (!canny_result.has_value()) {
    std::cerr << "Failed to apply Canny: " << canny_result.error().message() << std::endl;
    return 1;
  }

  core::Image canny_image = std::move(canny_result.value());

  // Save Canny result
  std::cout << "Saving Canny result: " << canny_path << std::endl;
  auto save_canny = adapter.save(canny_path, canny_image);
  if (!save_canny.has_value()) {
    std::cerr << "Failed to save Canny result: " << save_canny.error().message() << std::endl;
    return 1;
  }

  std::cout << "Success! Edge detection completed." << std::endl;
  return 0;
}
