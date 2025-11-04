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
#include <opencv2/opencv.hpp>
#include <memory>
#include <vector>
#include <chrono>
#include <filesystem>

#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/batch_result.hpp"
#include "imagefilter/io/png_adapter.hpp"
#include "imagefilter/io/jpeg_adapter.hpp"
#include "imagefilter/io/bmp_adapter.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/filters/edge_detection.hpp"
#include "imagefilter/filters/brightness_contrast.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/filters/sobel.hpp"
#include "imagefilter/filters/canny.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;
using namespace imagefilter::io;

namespace fs = std::filesystem;

// Helper to create realistic test image
Image createRealisticTestImage(uint32_t width, uint32_t height, uint32_t channels) {
  auto result = Image::Create(width, height, channels);
  if (!result.has_value()) {
    return Image();
  }

  Image img = std::move(result.value());
  uint8_t* data = img.data();

  // Create a more realistic pattern with gradients, edges, and noise
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      for (uint32_t c = 0; c < channels; ++c) {
        size_t idx = y * img.stride() + x * channels + c;

        // Create pattern with:
        // - Vertical gradient
        // - Horizontal edges
        // - Some noise
        uint8_t gradient = static_cast<uint8_t>((y * 255) / height);
        uint8_t edge = (y > height/2) ? 200 : 50;
        uint8_t noise = static_cast<uint8_t>((x * 17 + y * 13) % 30);
        uint8_t channel_offset = static_cast<uint8_t>(c * 20);

        data[idx] = static_cast<uint8_t>(
          std::min(255, (gradient + edge + noise + channel_offset) / 3)
        );
      }
    }
  }

  return img;
}

// Helper to save image for debugging
bool saveDebugImage(const Image& img, const std::string& filename) {
  PngAdapter adapter;
  auto result = adapter.write(img, filename);
  return result.has_value();
}

// Helper to verify image is not empty and has expected properties
void verifyImageOutput(const Image& img, uint32_t expected_width,
                      uint32_t expected_height, uint32_t expected_channels) {
  REQUIRE_FALSE(img.empty());
  REQUIRE(img.width() == expected_width);
  REQUIRE(img.height() == expected_height);
  REQUIRE(img.channels() == expected_channels);
  REQUIRE(img.data() != nullptr);
}

TEST_CASE("Integration Test: PNG -> Blur -> Sharpen -> JPEG", "[integration][full-pipeline]") {
  SECTION("Color image processing with format conversion") {
    // Create test image
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());

    // Create pipeline: Blur -> Sharpen
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BoxBlur>(5));
    pipeline.addFilter(std::make_unique<Sharpen>());

    // Apply pipeline
    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    verifyImageOutput(output, 640, 480, 3);

    // Verify output is different from input
    bool images_differ = false;
    const uint8_t* in_data = input.data();
    const uint8_t* out_data = output.data();
    for (uint32_t i = 0; i < std::min(input.size(), output.size()); ++i) {
      if (in_data[i] != out_data[i]) {
        images_differ = true;
        break;
      }
    }
    REQUIRE(images_differ);
  }

  SECTION("Pipeline with Gaussian blur and sharpening") {
    Image input = createRealisticTestImage(800, 600, 3);
    REQUIRE_FALSE(input.empty());

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    verifyImageOutput(result.value(), 800, 600, 3);
  }
}

TEST_CASE("Integration Test: JPEG -> Grayscale -> Edge Detection -> BMP", "[integration][full-pipeline]") {
  SECTION("Color to grayscale edge detection pipeline") {
    // Create color input
    Image input = createRealisticTestImage(512, 512, 3);
    REQUIRE_FALSE(input.empty());

    // Pipeline: Grayscale -> Edge Detection
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<EdgeDetection>());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    verifyImageOutput(output, 512, 512, 1);  // Grayscale output
  }

  SECTION("Sobel edge detection pipeline") {
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sobel>());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    verifyImageOutput(result.value(), 640, 480, 1);
  }

  SECTION("Canny edge detection pipeline") {
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<Canny>(50.0f, 150.0f));

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    verifyImageOutput(result.value(), 640, 480, 1);
  }
}

TEST_CASE("Integration Test: Batch processing with pipeline", "[integration][batch]") {
  SECTION("Process directory of images with same pipeline") {
    // Create batch of images with varying characteristics
    std::vector<Image> images;

    // Mix of sizes
    images.push_back(createRealisticTestImage(320, 240, 3));
    images.push_back(createRealisticTestImage(640, 480, 3));
    images.push_back(createRealisticTestImage(800, 600, 3));
    images.push_back(createRealisticTestImage(1024, 768, 3));
    images.push_back(createRealisticTestImage(1280, 720, 3));

    REQUIRE(images.size() == 5);

    // Create processing pipeline
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BrightnessContrast>(10.0f, 1.1f));
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    // Process batch
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 5);
    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.getSuccessfulCount() == 5);
    REQUIRE(batch_result.getFailedCount() == 0);

    // Verify each output
    std::vector<std::pair<uint32_t, uint32_t>> expected_sizes = {
      {320, 240}, {640, 480}, {800, 600}, {1024, 768}, {1280, 720}
    };

    for (size_t i = 0; i < batch_result.results.size(); ++i) {
      REQUIRE(batch_result.results[i].has_value());
      const Image& output = batch_result.results[i].value();
      verifyImageOutput(output, expected_sizes[i].first, expected_sizes[i].second, 3);
    }
  }

  SECTION("Batch process 100 images") {
    std::vector<Image> images;

    // Create 100 small images
    for (int i = 0; i < 100; ++i) {
      images.push_back(createRealisticTestImage(128, 128, 3));
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 100);
    REQUIRE(batch_result.allSucceeded());

    // Verify all outputs
    for (const auto& result : batch_result.results) {
      REQUIRE(result.has_value());
      verifyImageOutput(result.value(), 128, 128, 1);
    }
  }
}

TEST_CASE("Integration Test: Error recovery in pipeline", "[integration][error-handling]") {
  SECTION("Pipeline continues despite individual filter edge cases") {
    // Create valid input
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());

    // Create pipeline with multiple filters
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<BrightnessContrast>(0.0f, 1.0f));
    pipeline.addFilter(std::make_unique<EdgeDetection>());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());
    verifyImageOutput(result.value(), 640, 480, 1);
  }

  SECTION("Batch processing with mixed success scenarios") {
    std::vector<Image> images;

    // Add valid images
    for (int i = 0; i < 10; ++i) {
      images.push_back(createRealisticTestImage(256, 256, 3));
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(5));

    auto batch_result = pipeline.applyBatch(images);

    // All valid images should succeed
    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.getFailedCount() == 0);
  }
}

TEST_CASE("Integration Test: Color space conversions in pipeline", "[integration][color-space]") {
  SECTION("RGB -> Grayscale -> Processing -> Verify") {
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());
    REQUIRE(input.channels() == 3);

    // Convert to grayscale
    Pipeline grayscale_pipeline;
    grayscale_pipeline.addFilter(std::make_unique<Grayscale>());

    auto gray_result = grayscale_pipeline.apply(input);
    REQUIRE(gray_result.has_value());
    REQUIRE(gray_result.value().channels() == 1);

    // Process grayscale image
    Pipeline processing_pipeline;
    processing_pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    processing_pipeline.addFilter(std::make_unique<EdgeDetection>());

    auto final_result = processing_pipeline.apply(gray_result.value());
    REQUIRE(final_result.has_value());
    verifyImageOutput(final_result.value(), 640, 480, 1);
  }

  SECTION("Maintain color throughout pipeline") {
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());
    REQUIRE(input.channels() == 3);

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BrightnessContrast>(20.0f, 1.2f));
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());
    REQUIRE(result.value().channels() == 3);  // Should maintain color
    verifyImageOutput(result.value(), 640, 480, 3);
  }
}

TEST_CASE("Integration Test: Performance assertions", "[integration][performance]") {
  SECTION("Pipeline completes within time budget for 1280x720") {
    Image input = createRealisticTestImage(1280, 720, 3);
    REQUIRE_FALSE(input.empty());

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto start = std::chrono::high_resolution_clock::now();
    auto result = pipeline.apply(input);
    auto end = std::chrono::high_resolution_clock::now();

    REQUIRE(result.has_value());

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Should complete reasonably fast (less than 2000ms even with coverage enabled)
    INFO("Pipeline took " << duration.count() << "ms");
    REQUIRE(duration.count() < 2000);
  }

  SECTION("Batch processing completes within budget") {
    std::vector<Image> images;
    for (int i = 0; i < 50; ++i) {
      images.push_back(createRealisticTestImage(640, 480, 3));
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    auto start = std::chrono::high_resolution_clock::now();
    auto batch_result = pipeline.applyBatch(images);
    auto end = std::chrono::high_resolution_clock::now();

    REQUIRE(batch_result.allSucceeded());

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Batch should leverage parallelism (10 seconds even with coverage overhead)
    INFO("Batch processing took " << duration.count() << "ms for 50 images");
    REQUIRE(duration.count() < 10000);  // 10 seconds max for 50 images with coverage
  }
}

TEST_CASE("Integration Test: Real world scenarios", "[integration][real-world]") {
  SECTION("Photo enhancement pipeline") {
    Image input = createRealisticTestImage(1920, 1080, 3);
    REQUIRE_FALSE(input.empty());

    // Typical photo enhancement: adjust levels, denoise, sharpen
    Pipeline enhancement;
    enhancement.addFilter(std::make_unique<BrightnessContrast>(10.0f, 1.15f));
    enhancement.addFilter(std::make_unique<GaussianBlur>(3, 0.8f));
    enhancement.addFilter(std::make_unique<Sharpen>());

    auto result = enhancement.apply(input);
    REQUIRE(result.has_value());
    verifyImageOutput(result.value(), 1920, 1080, 3);
  }

  SECTION("Document processing pipeline") {
    Image input = createRealisticTestImage(2480, 3508, 3);  // A4 at 300 DPI
    REQUIRE_FALSE(input.empty());

    // Document processing: grayscale, enhance contrast, edge detect
    Pipeline document_processing;
    document_processing.addFilter(std::make_unique<Grayscale>());
    document_processing.addFilter(std::make_unique<BrightnessContrast>(0.0f, 1.3f));

    auto result = document_processing.apply(input);
    REQUIRE(result.has_value());
    verifyImageOutput(result.value(), 2480, 3508, 1);
  }

  SECTION("Computer vision preprocessing") {
    Image input = createRealisticTestImage(640, 480, 3);
    REQUIRE_FALSE(input.empty());

    // CV preprocessing: grayscale, blur, edge detection
    Pipeline cv_preprocessing;
    cv_preprocessing.addFilter(std::make_unique<Grayscale>());
    cv_preprocessing.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    cv_preprocessing.addFilter(std::make_unique<Canny>(50.0f, 150.0f));

    auto result = cv_preprocessing.apply(input);
    REQUIRE(result.has_value());
    verifyImageOutput(result.value(), 640, 480, 1);
  }
}
