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
 * @file example_color_transform.cpp
 * @brief Demonstrates color transformations: grayscale and sepia filters
 */

#include <iostream>
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/sepia.hpp"
#include "imagefilter/io/png_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter;

int main(int argc, char* argv[]) {
  if (argc != 4) {
    std::cerr << "Usage: " << argv[0] << " <input.png> <output_gray.png> <output_sepia.png>\n";
    return 1;
  }

  const char* input_path = argv[1];
  const char* gray_path = argv[2];
  const char* sepia_path = argv[3];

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

  // Apply grayscale filter
  std::cout << "Converting to grayscale..." << std::endl;
  filters::Grayscale gray_filter;
  auto gray_result = gray_filter.apply(image);

  if (!gray_result.has_value()) {
    std::cerr << "Failed to apply grayscale: " << gray_result.error().message() << std::endl;
    return 1;
  }

  core::Image gray_image = std::move(gray_result.value());

  // Save grayscale image
  std::cout << "Saving grayscale image: " << gray_path << std::endl;
  auto save_gray = adapter.save(gray_path, gray_image);
  if (!save_gray.has_value()) {
    std::cerr << "Failed to save grayscale: " << save_gray.error().message() << std::endl;
    return 1;
  }

  // Apply sepia filter to original image
  std::cout << "Applying sepia tone..." << std::endl;
  filters::Sepia sepia_filter;
  auto sepia_result = sepia_filter.apply(image);

  if (!sepia_result.has_value()) {
    std::cerr << "Failed to apply sepia: " << sepia_result.error().message() << std::endl;
    return 1;
  }

  core::Image sepia_image = std::move(sepia_result.value());

  // Save sepia image
  std::cout << "Saving sepia image: " << sepia_path << std::endl;
  auto save_sepia = adapter.save(sepia_path, sepia_image);
  if (!save_sepia.has_value()) {
    std::cerr << "Failed to save sepia: " << save_sepia.error().message() << std::endl;
    return 1;
  }

  std::cout << "Success! Color transformations completed." << std::endl;
  return 0;
}
