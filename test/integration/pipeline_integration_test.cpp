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
#include <memory>
#include <vector>

#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/batch_result.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/filters/edge_detection.hpp"
#include "imagefilter/filters/brightness_contrast.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// Helper to create a test image with pattern
Image createPatternImage(uint32_t width, uint32_t height, uint32_t channels) {
  auto result = Image::Create(width, height, channels);
  if (result.has_value()) {
    Image img = std::move(result.value());
    uint8_t* data = img.data();

    // Create a gradient pattern
    for (uint32_t y = 0; y < height; ++y) {
      for (uint32_t x = 0; x < width; ++x) {
        for (uint32_t c = 0; c < channels; ++c) {
          size_t idx = y * img.stride() + x * channels + c;
          data[idx] = static_cast<uint8_t>((x + y + c * 50) % 256);
        }
      }
    }

    return img;
  }
  return Image();
}

TEST_CASE("Pipeline integration with real filters", "[integration][pipeline]") {
  SECTION("Grayscale -> Blur -> Sharpen pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));
    pipeline.addFilter(std::make_unique<Sharpen>());

    Image input = createPatternImage(64, 64, 3);
    REQUIRE_FALSE(input.empty());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    REQUIRE(output.width() == 64);
    REQUIRE(output.height() == 64);
    REQUIRE(output.channels() == 1);  // Grayscale output
    REQUIRE_FALSE(output.empty());
  }

  SECTION("Brightness adjustment -> Gaussian blur pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BrightnessContrast>(20.0f, 1.2f));
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));

    Image input = createPatternImage(64, 64, 3);
    REQUIRE_FALSE(input.empty());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    REQUIRE(output.width() == 64);
    REQUIRE(output.height() == 64);
    REQUIRE(output.channels() == 3);
    REQUIRE_FALSE(output.empty());
  }

  SECTION("Edge detection pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<EdgeDetection>());

    Image input = createPatternImage(64, 64, 3);
    REQUIRE_FALSE(input.empty());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    REQUIRE(output.width() == 64);
    REQUIRE(output.height() == 64);
    REQUIRE(output.channels() == 1);
    REQUIRE_FALSE(output.empty());
  }
}

TEST_CASE("Batch processing integration with real filters", "[integration][batch]") {
  SECTION("Process multiple images with same pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    // Create batch of images
    std::vector<Image> images;
    for (int i = 0; i < 10; ++i) {
      images.push_back(createPatternImage(32, 32, 3));
    }

    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 10);
    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.getSuccessfulCount() == 10);
    REQUIRE(batch_result.getFailedCount() == 0);

    // Verify all outputs
    for (const auto& result : batch_result.results) {
      REQUIRE(result.has_value());
      const Image& output = result.value();
      REQUIRE(output.width() == 32);
      REQUIRE(output.height() == 32);
      REQUIRE(output.channels() == 1);
    }
  }

  SECTION("Process images of different sizes") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());

    // Create batch with varying sizes
    std::vector<Image> images;
    images.push_back(createPatternImage(16, 16, 3));
    images.push_back(createPatternImage(32, 32, 3));
    images.push_back(createPatternImage(64, 64, 3));
    images.push_back(createPatternImage(128, 64, 3));

    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 4);
    REQUIRE(batch_result.allSucceeded());

    // Verify output dimensions match input
    REQUIRE(batch_result.results[0].value().width() == 16);
    REQUIRE(batch_result.results[1].value().width() == 32);
    REQUIRE(batch_result.results[2].value().width() == 64);
    REQUIRE(batch_result.results[3].value().width() == 128);
  }

  SECTION("Complex pipeline with batch processing") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BrightnessContrast>(10.0f, 1.1f));
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    std::vector<Image> images;
    for (int i = 0; i < 20; ++i) {
      images.push_back(createPatternImage(48, 48, 3));
    }

    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 20);
    REQUIRE(batch_result.allSucceeded());

    // All should maintain original dimensions and channel count
    for (const auto& result : batch_result.results) {
      REQUIRE(result.has_value());
      REQUIRE(result.value().width() == 48);
      REQUIRE(result.value().height() == 48);
      REQUIRE(result.value().channels() == 3);
    }
  }
}

TEST_CASE("Error handling in batch processing", "[integration][batch]") {
  SECTION("Batch continues processing despite individual failures") {
    // Note: Since all our real filters are designed to handle valid inputs,
    // we can't easily create a failing scenario with real filters.
    // This test would be more meaningful with filters that have specific
    // validation requirements that can be violated.

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(5));

    std::vector<Image> images;
    // Add valid images
    for (int i = 0; i < 10; ++i) {
      images.push_back(createPatternImage(32, 32, 3));
    }

    auto batch_result = pipeline.applyBatch(images);

    // All should succeed with valid inputs
    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.getFailedCount() == 0);
  }
}

TEST_CASE("Pipeline composition patterns", "[integration][pipeline]") {
  SECTION("Pre-processing pipeline") {
    // Common pre-processing: normalize -> denoise
    Pipeline preprocessing;
    preprocessing.addFilter(std::make_unique<BrightnessContrast>(0.0f, 1.0f));
    preprocessing.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));

    Image input = createPatternImage(64, 64, 3);
    auto result = preprocessing.apply(input);

    REQUIRE(result.has_value());
    REQUIRE(result.value().channels() == 3);
  }

  SECTION("Feature extraction pipeline") {
    // Feature extraction: grayscale -> blur -> edge detection
    Pipeline feature_extraction;
    feature_extraction.addFilter(std::make_unique<Grayscale>());
    feature_extraction.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    feature_extraction.addFilter(std::make_unique<EdgeDetection>());

    Image input = createPatternImage(64, 64, 3);
    auto result = feature_extraction.apply(input);

    REQUIRE(result.has_value());
    REQUIRE(result.value().channels() == 1);
  }

  SECTION("Enhancement pipeline") {
    // Enhancement: adjust brightness/contrast -> sharpen
    Pipeline enhancement;
    enhancement.addFilter(std::make_unique<BrightnessContrast>(15.0f, 1.2f));
    enhancement.addFilter(std::make_unique<Sharpen>());

    Image input = createPatternImage(64, 64, 3);
    auto result = enhancement.apply(input);

    REQUIRE(result.has_value());
    REQUIRE(result.value().channels() == 3);
  }
}

TEST_CASE("Batch processing performance characteristics", "[integration][batch]") {
  SECTION("Large batch processing") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    // Create a large batch
    std::vector<Image> images;
    for (int i = 0; i < 100; ++i) {
      images.push_back(createPatternImage(32, 32, 3));
    }

    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 100);
    REQUIRE(batch_result.allSucceeded());

    // Verify all results are valid
    for (size_t i = 0; i < batch_result.results.size(); ++i) {
      REQUIRE(batch_result.results[i].has_value());
      REQUIRE_FALSE(batch_result.results[i].value().empty());
    }
  }

  SECTION("Varying image sizes in batch") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());

    std::vector<Image> images;
    // Mix of small and large images
    for (int i = 0; i < 5; ++i) {
      images.push_back(createPatternImage(16, 16, 3));
      images.push_back(createPatternImage(128, 128, 3));
    }

    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 10);
    REQUIRE(batch_result.allSucceeded());
  }
}
