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
 * @file example_batch_processing.cpp
 * @brief Demonstrates batch processing of multiple images
 */

#include <iostream>
#include <filesystem>
#include <vector>
#include "imagefilter/filters/sepia.hpp"
#include "imagefilter/io/png_adapter.hpp"
#include "imagefilter/io/jpeg_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter;
namespace fs = std::filesystem;

int main(int argc, char* argv[]) {
  if (argc != 3) {
    std::cerr << "Usage: " << argv[0] << " <input_dir> <output_dir>\n";
    std::cerr << "  Processes all PNG and JPEG images in input_dir\n";
    return 1;
  }

  const char* input_dir = argv[1];
  const char* output_dir = argv[2];

  // Check if input directory exists
  if (!fs::exists(input_dir) || !fs::is_directory(input_dir)) {
    std::cerr << "Input directory does not exist: " << input_dir << std::endl;
    return 1;
  }

  // Create output directory if it doesn't exist
  if (!fs::exists(output_dir)) {
    fs::create_directories(output_dir);
    std::cout << "Created output directory: " << output_dir << std::endl;
  }

  // Collect all image files
  std::vector<fs::path> image_files;
  for (const auto& entry : fs::directory_iterator(input_dir)) {
    if (entry.is_regular_file()) {
      auto ext = entry.path().extension().string();
      if (ext == ".png" || ext == ".PNG" || ext == ".jpg" ||
          ext == ".jpeg" || ext == ".JPG" || ext == ".JPEG") {
        image_files.push_back(entry.path());
      }
    }
  }

  if (image_files.empty()) {
    std::cout << "No image files found in " << input_dir << std::endl;
    return 0;
  }

  std::cout << "Found " << image_files.size() << " image(s) to process" << std::endl;

  // Create filter
  filters::Sepia sepia_filter;

  // Process each image
  int success_count = 0;
  int failed_count = 0;

  for (const auto& input_file : image_files) {
    std::cout << "\nProcessing: " << input_file.filename() << std::endl;

    // Determine adapter based on file extension
    std::unique_ptr<io::FormatAdapter> adapter;
    auto ext = input_file.extension().string();
    if (ext == ".png" || ext == ".PNG") {
      adapter = std::make_unique<io::PNGAdapter>();
    } else {
      adapter = std::make_unique<io::JPEGAdapter>();
    }

    // Load image
    auto load_result = adapter->load(input_file.string().c_str());
    if (!load_result.has_value()) {
      std::cerr << "  Failed to load: " << load_result.error().message() << std::endl;
      failed_count++;
      continue;
    }

    core::Image image = std::move(load_result.value());
    std::cout << "  Size: " << image.width() << "x" << image.height() << std::endl;

    // Apply filter
    auto filter_result = sepia_filter.apply(image);
    if (!filter_result.has_value()) {
      std::cerr << "  Failed to apply filter: " << filter_result.error().message() << std::endl;
      failed_count++;
      continue;
    }

    core::Image processed = std::move(filter_result.value());

    // Save to output directory with same name
    fs::path output_file = fs::path(output_dir) / input_file.filename();
    auto save_result = adapter->save(output_file.string().c_str(), processed);
    if (!save_result.has_value()) {
      std::cerr << "  Failed to save: " << save_result.error().message() << std::endl;
      failed_count++;
      continue;
    }

    std::cout << "  Saved to: " << output_file << std::endl;
    success_count++;
  }

  std::cout << "\n=== Batch Processing Complete ===" << std::endl;
  std::cout << "Successfully processed: " << success_count << std::endl;
  std::cout << "Failed: " << failed_count << std::endl;

  return (failed_count > 0) ? 1 : 0;
}
