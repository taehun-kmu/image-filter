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

#include <catch2/catch_test_macros.hpp>
#include <catch2/benchmark/catch_benchmark.hpp>
#include <cstring>
#include <memory>
#include <vector>
#include <chrono>
#include <iostream>

#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;

// Simple filter for benchmarking
class SimpleIncrementFilter : public IFilter {
 public:
  Result<Image> apply(const Image& input) const override {
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return output_result;
    }
    Image output = std::move(output_result.value());

    const uint8_t* input_data = input.data();
    uint8_t* output_data = output.data();

    // Simple transformation
    for (size_t i = 0; i < input.size(); ++i) {
      output_data[i] = static_cast<uint8_t>(input_data[i] + 1);
    }

    return Result<Image>(std::move(output));
  }
};

// Helper to create test images
std::vector<Image> createTestBatch(size_t count, uint32_t width, uint32_t height) {
  std::vector<Image> images;
  for (size_t i = 0; i < count; ++i) {
    auto result = Image::Create(width, height, 3);
    if (result.has_value()) {
      Image img = std::move(result.value());
      // Fill with some pattern
      uint8_t* data = img.data();
      for (size_t j = 0; j < img.size(); ++j) {
        data[j] = static_cast<uint8_t>((i + j) % 256);
      }
      images.push_back(std::move(img));
    }
  }
  return images;
}

TEST_CASE("Batch processing performance comparison", "[benchmark][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
  pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
  pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());

  SECTION("Small images (64x64), many images") {
    auto images = createTestBatch(100, 64, 64);

    BENCHMARK("Parallel batch processing (100 x 64x64)") {
      return pipeline.applyBatch(images);
    };

    // Measure serial processing for comparison
    auto start = std::chrono::high_resolution_clock::now();
    size_t successful = 0;
    for (const auto& img : images) {
      auto result = pipeline.apply(img);
      if (result.has_value()) {
        ++successful;
      }
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto serial_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    INFO("Serial processing time: " << serial_time << "ms");
    INFO("Successful: " << successful << "/" << images.size());
  }

  SECTION("Medium images (256x256)") {
    auto images = createTestBatch(50, 256, 256);

    BENCHMARK("Parallel batch processing (50 x 256x256)") {
      return pipeline.applyBatch(images);
    };

    auto start = std::chrono::high_resolution_clock::now();
    size_t successful = 0;
    for (const auto& img : images) {
      auto result = pipeline.apply(img);
      if (result.has_value()) {
        ++successful;
      }
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto serial_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    INFO("Serial processing time: " << serial_time << "ms");
    INFO("Successful: " << successful << "/" << images.size());
  }

  SECTION("Large images (512x512)") {
    auto images = createTestBatch(20, 512, 512);

    BENCHMARK("Parallel batch processing (20 x 512x512)") {
      return pipeline.applyBatch(images);
    };

    auto start = std::chrono::high_resolution_clock::now();
    size_t successful = 0;
    for (const auto& img : images) {
      auto result = pipeline.apply(img);
      if (result.has_value()) {
        ++successful;
      }
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto serial_time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    INFO("Serial processing time: " << serial_time << "ms");
    INFO("Successful: " << successful << "/" << images.size());
  }
}

TEST_CASE("Batch processing scalability", "[benchmark][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());

  SECTION("Varying batch sizes") {
    for (size_t batch_size : {10, 50, 100, 200}) {
      auto images = createTestBatch(batch_size, 128, 128);

      auto benchmark_name = "Batch size " + std::to_string(batch_size);
      BENCHMARK(benchmark_name.c_str()) {
        return pipeline.applyBatch(images);
      };
    }
  }
}

TEST_CASE("Pipeline complexity impact", "[benchmark][batch]") {
  auto images = createTestBatch(50, 128, 128);

  SECTION("Single filter") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());

    BENCHMARK("1 filter") {
      return pipeline.applyBatch(images);
    };
  }

  SECTION("Three filters") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());

    BENCHMARK("3 filters") {
      return pipeline.applyBatch(images);
    };
  }

  SECTION("Five filters") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());
    pipeline.addFilter(std::make_unique<SimpleIncrementFilter>());

    BENCHMARK("5 filters") {
      return pipeline.applyBatch(images);
    };
  }
}
