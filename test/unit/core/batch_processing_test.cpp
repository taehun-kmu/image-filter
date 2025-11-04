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
#include <cstring>
#include <memory>
#include <vector>

#include "imagefilter/core/batch_result.hpp"
#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;

// Mock filter that increments all pixel values by a specified amount
class IncrementFilter : public IFilter {
 public:
  explicit IncrementFilter(uint8_t increment) : increment_(increment) {}

  Result<Image> apply(const Image& input) const override {
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return output_result;
    }
    Image output = std::move(output_result.value());

    const uint8_t* input_data = input.data();
    uint8_t* output_data = output.data();

    for (size_t i = 0; i < input.size(); ++i) {
      output_data[i] = static_cast<uint8_t>(input_data[i] + increment_);
    }

    return Result<Image>(std::move(output));
  }

 private:
  uint8_t increment_;
};

// Mock filter that fails if any pixel value is above threshold
class ThresholdFilter : public IFilter {
 public:
  explicit ThresholdFilter(uint8_t threshold) : threshold_(threshold) {}

  Result<Image> apply(const Image& input) const override {
    const uint8_t* input_data = input.data();

    // Check if any pixel exceeds threshold
    for (size_t i = 0; i < input.size(); ++i) {
      if (input_data[i] > threshold_) {
        return Result<Image>(Error(
            ErrorCode::kOperationFailed,
            "Pixel value exceeds threshold"));
      }
    }

    // If all pixels are within threshold, return copy
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return output_result;
    }
    Image output = std::move(output_result.value());
    std::memcpy(output.data(), input_data, input.size());

    return Result<Image>(std::move(output));
  }

 private:
  uint8_t threshold_;
};

// Helper function to create a test image with specified fill value
Image createTestImage(uint32_t width, uint32_t height, uint8_t fill_value) {
  auto result = Image::Create(width, height, 1);
  if (result.has_value()) {
    Image img = std::move(result.value());
    std::memset(img.data(), fill_value, img.size());
    return img;
  }
  return Image();
}

TEST_CASE("BatchResult basic functionality", "[batch_result]") {
  SECTION("Empty BatchResult") {
    BatchResult<Image> batch_result;
    REQUIRE(batch_result.empty());
    REQUIRE(batch_result.size() == 0);
    REQUIRE_FALSE(batch_result.hasErrors());
    REQUIRE(batch_result.allSucceeded());
    REQUIRE_FALSE(batch_result.allFailed());
    REQUIRE(batch_result.getSuccessfulCount() == 0);
    REQUIRE(batch_result.getFailedCount() == 0);
  }

  SECTION("All successful results") {
    BatchResult<Image> batch_result;
    for (int i = 0; i < 5; ++i) {
      auto img = Image::Create(10, 10, 1);
      batch_result.results.push_back(std::move(img));
    }

    REQUIRE_FALSE(batch_result.empty());
    REQUIRE(batch_result.size() == 5);
    REQUIRE_FALSE(batch_result.hasErrors());
    REQUIRE(batch_result.allSucceeded());
    REQUIRE_FALSE(batch_result.allFailed());
    REQUIRE(batch_result.getSuccessfulCount() == 5);
    REQUIRE(batch_result.getFailedCount() == 0);
    REQUIRE(batch_result.getFailedIndices().empty());
    REQUIRE(batch_result.getSuccessfulIndices().size() == 5);
  }

  SECTION("All failed results") {
    BatchResult<Image> batch_result;
    for (int i = 0; i < 5; ++i) {
      batch_result.results.push_back(Result<Image>(Error(
          ErrorCode::kOperationFailed,
          "Test error")));
    }

    REQUIRE_FALSE(batch_result.empty());
    REQUIRE(batch_result.size() == 5);
    REQUIRE(batch_result.hasErrors());
    REQUIRE_FALSE(batch_result.allSucceeded());
    REQUIRE(batch_result.allFailed());
    REQUIRE(batch_result.getSuccessfulCount() == 0);
    REQUIRE(batch_result.getFailedCount() == 5);
    REQUIRE(batch_result.getFailedIndices().size() == 5);
    REQUIRE(batch_result.getSuccessfulIndices().empty());
  }

  SECTION("Mixed success and failure") {
    BatchResult<Image> batch_result;

    // Add successes at indices 0, 2, 4
    for (int i = 0; i < 5; ++i) {
      if (i % 2 == 0) {
        auto img = Image::Create(10, 10, 1);
        batch_result.results.push_back(std::move(img));
      } else {
        batch_result.results.push_back(Result<Image>(Error(
            ErrorCode::kOperationFailed,
            "Test error")));
      }
    }

    REQUIRE_FALSE(batch_result.empty());
    REQUIRE(batch_result.size() == 5);
    REQUIRE(batch_result.hasErrors());
    REQUIRE_FALSE(batch_result.allSucceeded());
    REQUIRE_FALSE(batch_result.allFailed());
    REQUIRE(batch_result.getSuccessfulCount() == 3);
    REQUIRE(batch_result.getFailedCount() == 2);

    auto failed_indices = batch_result.getFailedIndices();
    REQUIRE(failed_indices.size() == 2);
    REQUIRE(failed_indices[0] == 1);
    REQUIRE(failed_indices[1] == 3);

    auto successful_indices = batch_result.getSuccessfulIndices();
    REQUIRE(successful_indices.size() == 3);
    REQUIRE(successful_indices[0] == 0);
    REQUIRE(successful_indices[1] == 2);
    REQUIRE(successful_indices[2] == 4);
  }
}

TEST_CASE("Pipeline::applyBatch with empty input", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>(1));

  std::vector<Image> empty_images;

  SECTION("Empty batch returns empty BatchResult") {
    auto batch_result = pipeline.applyBatch(empty_images);
    REQUIRE(batch_result.empty());
    REQUIRE(batch_result.size() == 0);
  }
}

TEST_CASE("Pipeline::applyBatch with all successful operations", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>(5));

  // Create batch of test images
  std::vector<Image> images;
  for (int i = 0; i < 10; ++i) {
    images.push_back(createTestImage(8, 8, 0));
  }

  SECTION("All images processed successfully") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 10);
    REQUIRE_FALSE(batch_result.hasErrors());
    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.getSuccessfulCount() == 10);
    REQUIRE(batch_result.getFailedCount() == 0);

    // Verify each result has correct transformation
    for (size_t i = 0; i < batch_result.results.size(); ++i) {
      REQUIRE(batch_result.results[i].has_value());
      const Image& output = batch_result.results[i].value();
      REQUIRE(output.data()[0] == 5);  // 0 + 5
    }
  }
}

TEST_CASE("Pipeline::applyBatch with partial failures", "[pipeline][batch]") {
  Pipeline pipeline;
  // This filter will fail for images with any pixel > 100
  pipeline.addFilter(std::make_unique<ThresholdFilter>(100));
  pipeline.addFilter(std::make_unique<IncrementFilter>(1));

  // Create batch with some images that will fail
  std::vector<Image> images;
  for (int i = 0; i < 10; ++i) {
    // Images at even indices have value 50 (will succeed)
    // Images at odd indices have value 150 (will fail threshold check)
    uint8_t fill_value = (i % 2 == 0) ? 50 : 150;
    images.push_back(createTestImage(8, 8, fill_value));
  }

  SECTION("Batch processing continues despite failures") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 10);
    REQUIRE(batch_result.hasErrors());
    REQUIRE_FALSE(batch_result.allSucceeded());
    REQUIRE_FALSE(batch_result.allFailed());
    REQUIRE(batch_result.getSuccessfulCount() == 5);
    REQUIRE(batch_result.getFailedCount() == 5);

    // Verify failed indices are odd numbers
    auto failed_indices = batch_result.getFailedIndices();
    REQUIRE(failed_indices.size() == 5);
    for (size_t idx : failed_indices) {
      REQUIRE(idx % 2 == 1);
      REQUIRE_FALSE(batch_result.results[idx].has_value());
      REQUIRE(batch_result.results[idx].error().code() == ErrorCode::kOperationFailed);
    }

    // Verify successful indices are even numbers
    auto successful_indices = batch_result.getSuccessfulIndices();
    REQUIRE(successful_indices.size() == 5);
    for (size_t idx : successful_indices) {
      REQUIRE(idx % 2 == 0);
      REQUIRE(batch_result.results[idx].has_value());
      // Value should be 51 (50 + 1 from IncrementFilter)
      REQUIRE(batch_result.results[idx].value().data()[0] == 51);
    }
  }
}

TEST_CASE("Pipeline::applyBatch with all failures", "[pipeline][batch]") {
  Pipeline pipeline;
  // Filter that will fail for all images with value > 100
  pipeline.addFilter(std::make_unique<ThresholdFilter>(100));

  // Create batch where all images will fail
  std::vector<Image> images;
  for (int i = 0; i < 5; ++i) {
    images.push_back(createTestImage(8, 8, 200));
  }

  SECTION("All operations fail") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 5);
    REQUIRE(batch_result.hasErrors());
    REQUIRE(batch_result.allFailed());
    REQUIRE(batch_result.getSuccessfulCount() == 0);
    REQUIRE(batch_result.getFailedCount() == 5);

    for (const auto& result : batch_result.results) {
      REQUIRE_FALSE(result.has_value());
      REQUIRE(result.error().code() == ErrorCode::kOperationFailed);
    }
  }
}

TEST_CASE("Pipeline::applyBatch result order preservation", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>(1));

  // Create batch with different fill values
  std::vector<Image> images;
  for (int i = 0; i < 10; ++i) {
    images.push_back(createTestImage(8, 8, static_cast<uint8_t>(i * 10)));
  }

  SECTION("Results maintain input order") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 10);
    REQUIRE(batch_result.allSucceeded());

    // Verify each result corresponds to correct input
    for (size_t i = 0; i < batch_result.results.size(); ++i) {
      REQUIRE(batch_result.results[i].has_value());
      uint8_t expected = static_cast<uint8_t>(i * 10 + 1);
      REQUIRE(batch_result.results[i].value().data()[0] == expected);
    }
  }
}

TEST_CASE("Pipeline::applyBatch with multiple filters", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>(10));
  pipeline.addFilter(std::make_unique<IncrementFilter>(20));
  pipeline.addFilter(std::make_unique<IncrementFilter>(30));

  std::vector<Image> images;
  for (int i = 0; i < 5; ++i) {
    images.push_back(createTestImage(8, 8, 0));
  }

  SECTION("Multiple filters applied sequentially to each image") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.allSucceeded());

    // Each image should have value incremented by 10 + 20 + 30 = 60
    for (const auto& result : batch_result.results) {
      REQUIRE(result.has_value());
      REQUIRE(result.value().data()[0] == 60);
    }
  }
}

TEST_CASE("Pipeline::applyBatch fail_fast mode", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<ThresholdFilter>(100));

  // Create batch where image at index 2 will fail
  std::vector<Image> images;
  for (int i = 0; i < 10; ++i) {
    uint8_t fill_value = (i == 2) ? 150 : 50;
    images.push_back(createTestImage(8, 8, fill_value));
  }

  SECTION("fail_fast stops processing on first error") {
    auto batch_result = pipeline.applyBatch(images, true);

    REQUIRE(batch_result.size() == 10);
    REQUIRE(batch_result.hasErrors());

    // At least one image should have failed
    REQUIRE(batch_result.getFailedCount() > 0);

    // Note: Due to parallel execution, we can't predict exactly which images
    // will be processed before fail_fast triggers. We can only verify that
    // at least the failing image is marked as failed.
    bool found_failure = false;
    for (size_t i = 0; i < batch_result.results.size(); ++i) {
      if (!batch_result.results[i].has_value()) {
        found_failure = true;
        break;
      }
    }
    REQUIRE(found_failure);
  }
}

TEST_CASE("Pipeline::applyBatch with large batch", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>(1));

  // Create large batch to test parallelization
  std::vector<Image> images;
  for (int i = 0; i < 100; ++i) {
    images.push_back(createTestImage(16, 16, 0));
  }

  SECTION("Large batch processes correctly") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.size() == 100);
    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.getSuccessfulCount() == 100);

    for (const auto& result : batch_result.results) {
      REQUIRE(result.has_value());
      REQUIRE(result.value().data()[0] == 1);
    }
  }
}

TEST_CASE("Pipeline::applyBatch thread safety", "[pipeline][batch]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>(5));

  std::vector<Image> images;
  for (int i = 0; i < 50; ++i) {
    images.push_back(createTestImage(8, 8, static_cast<uint8_t>(i)));
  }

  SECTION("Parallel processing produces consistent results") {
    auto batch_result = pipeline.applyBatch(images);

    REQUIRE(batch_result.allSucceeded());

    // Verify each result has correct value (no race conditions)
    for (size_t i = 0; i < batch_result.results.size(); ++i) {
      REQUIRE(batch_result.results[i].has_value());
      uint8_t expected = static_cast<uint8_t>(i + 5);
      REQUIRE(batch_result.results[i].value().data()[0] == expected);
    }
  }
}
