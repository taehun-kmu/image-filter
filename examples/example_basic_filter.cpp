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
 * @file example_basic_filter.cpp
 * @brief Demonstrates basic filter usage: load image, apply blur, save result
 */

#include <iostream>
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/io/png_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter;

int main(int argc, char* argv[]) {
  if (argc != 3) {
    std::cerr << "Usage: " << argv[0] << " <input.png> <output.png>\n";
    return 1;
  }

  const char* input_path = argv[1];
  const char* output_path = argv[2];

  // Load input image
  std::cout << "Loading image: " << input_path << std::endl;
  io::PNGAdapter adapter;
  auto load_result = adapter.load(input_path);

  if (!load_result.has_value()) {
    std::cerr << "Failed to load image: " << load_result.error().message() << std::endl;
    return 1;
  }

  core::Image image = std::move(load_result.value());
  std::cout << "Image loaded: " << image.width() << "x" << image.height()
            << " with " << image.channels() << " channels" << std::endl;

  // Apply box blur filter
  std::cout << "Applying 5x5 box blur filter..." << std::endl;
  filters::BoxBlur blur_filter(5);
  auto filter_result = blur_filter.apply(image);

  if (!filter_result.has_value()) {
    std::cerr << "Failed to apply filter: " << filter_result.error().message() << std::endl;
    return 1;
  }

  core::Image blurred_image = std::move(filter_result.value());

  // Save output image
  std::cout << "Saving result: " << output_path << std::endl;
  auto save_result = adapter.save(output_path, blurred_image);

  if (!save_result.has_value()) {
    std::cerr << "Failed to save image: " << save_result.error().message() << std::endl;
    return 1;
  }

  std::cout << "Success! Blurred image saved to " << output_path << std::endl;
  return 0;
}
