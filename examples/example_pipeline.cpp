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
 * @file example_pipeline.cpp
 * @brief Demonstrates chaining multiple filters using Pipeline
 */

#include <iostream>
#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/filters/brightness_contrast.hpp"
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
  std::cout << "Image loaded: " << image.width() << "x" << image.height() << std::endl;

  // Create a pipeline with multiple filters
  std::cout << "Building filter pipeline:" << std::endl;
  std::cout << "  1. Gaussian Blur (5x5, sigma=1.0)" << std::endl;
  std::cout << "  2. Sharpen" << std::endl;
  std::cout << "  3. Brightness/Contrast (brightness=1.2, contrast=1.1)" << std::endl;

  core::Pipeline pipeline;
  pipeline.addFilter(std::make_unique<filters::GaussianBlur>(5, 1.0));
  pipeline.addFilter(std::make_unique<filters::Sharpen>());
  pipeline.addFilter(std::make_unique<filters::BrightnessContrast>(1.2, 1.1));

  // Apply the entire pipeline
  std::cout << "Applying pipeline..." << std::endl;
  auto result = pipeline.apply(image);

  if (!result.has_value()) {
    std::cerr << "Pipeline failed: " << result.error().message() << std::endl;
    return 1;
  }

  core::Image processed_image = std::move(result.value());

  // Save output image
  std::cout << "Saving result: " << output_path << std::endl;
  auto save_result = adapter.save(output_path, processed_image);

  if (!save_result.has_value()) {
    std::cerr << "Failed to save image: " << save_result.error().message() << std::endl;
    return 1;
  }

  std::cout << "Success! Pipeline processing completed." << std::endl;
  return 0;
}
