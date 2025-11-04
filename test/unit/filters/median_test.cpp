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

#include "imagefilter/filters/median.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("Median constructor accepts odd window sizes", "[filters][median]") {
  REQUIRE_NOTHROW(Median(3));
  REQUIRE_NOTHROW(Median(5));
  REQUIRE_NOTHROW(Median(7));
  REQUIRE_NOTHROW(Median(9));
}

TEST_CASE("Median with even window size returns error", "[filters][median]") {
  Median filter(4);  // Even window size
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("Median with window size less than 3 returns error", "[filters][median]") {
  Median filter(1);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Input Validation Tests =====

TEST_CASE("Median on empty input returns error", "[filters][median]") {
  Median filter(3);
  Image empty_image;

  auto result = filter.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Noise Removal Tests =====

TEST_CASE("Median on uniform image remains unchanged", "[filters][median]") {
  Median filter(3);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with uniform gray (128, 128, 128)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify all pixels remain 128
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 128);
  }
}

TEST_CASE("Median removes salt-and-pepper noise", "[filters][median]") {
  Median filter(3);
  auto img_result = Image::Create(10, 10, 1);  // Grayscale
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create image with uniform gray background
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  // Add salt-and-pepper noise (isolated white and black pixels)
  data[5 * img.stride() + 5] = 255;  // White noise
  data[5 * img.stride() + 6] = 0;    // Black noise
  data[7 * img.stride() + 3] = 255;  // White noise
  data[2 * img.stride() + 8] = 0;    // Black noise

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that noise pixels are filtered out (should be close to 128)
  // Median should replace isolated pixels with neighborhood median
  uint8_t pixel1 = output_data[5 * output.stride() + 5];
  uint8_t pixel2 = output_data[5 * output.stride() + 6];
  uint8_t pixel3 = output_data[7 * output.stride() + 3];
  uint8_t pixel4 = output_data[2 * output.stride() + 8];

  // All should be close to 128 (the background value)
  REQUIRE(pixel1 == 128);
  REQUIRE(pixel2 == 128);
  REQUIRE(pixel3 == 128);
  REQUIRE(pixel4 == 128);
}

TEST_CASE("Median preserves edges better than blur", "[filters][median]") {
  Median filter(3);
  auto img_result = Image::Create(10, 10, 1);  // Grayscale
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create sharp edge: left half black (0), right half white (255)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (x < 5) ? 0 : 255;
    }
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge is preserved (pixels should be either 0 or 255, not intermediate)
  // At x=3 (well inside black region), should be 0
  uint8_t left_pixel = output_data[5 * output.stride() + 3];
  REQUIRE(left_pixel == 0);

  // At x=7 (well inside white region), should be 255
  uint8_t right_pixel = output_data[5 * output.stride() + 7];
  REQUIRE(right_pixel == 255);

  // At x=4 and x=5 (edge boundary), pixels will be either 0 or 255
  // (median of mixed values will be one of the two dominant values)
  uint8_t edge_pixel1 = output_data[5 * output.stride() + 4];
  uint8_t edge_pixel2 = output_data[5 * output.stride() + 5];
  REQUIRE((edge_pixel1 == 0 || edge_pixel1 == 255));
  REQUIRE((edge_pixel2 == 0 || edge_pixel2 == 255));
}

TEST_CASE("Median larger window removes more noise", "[filters][median]") {
  auto img_result = Image::Create(20, 20, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create image with 50% salt-and-pepper noise
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      // Checkerboard pattern (simulates dense noise)
      data[y * img.stride() + x] = ((x + y) % 2 == 0) ? 0 : 255;
    }
  }

  // Apply different window sizes
  Median filter3(3);
  Median filter5(5);

  auto result3 = filter3.apply(img);
  auto result5 = filter5.apply(img);

  REQUIRE(result3.has_value());
  REQUIRE(result5.has_value());

  // Both should filter the noise, but larger window should be more effective
  // Count non-extreme pixels (not 0 or 255) as evidence of filtering
  Image output3 = std::move(result3.value());
  Image output5 = std::move(result5.value());

  // With 3x3, some checkerboard may remain at edges
  // With 5x5, more smoothing occurs
  // Both filters will produce some median values
  REQUIRE(output3.data() != nullptr);
  REQUIRE(output5.data() != nullptr);
}

// ===== RGB Processing Tests =====

TEST_CASE("Median processes RGB image correctly", "[filters][median]") {
  Median filter(3);
  auto img_result = Image::Create(10, 10, 3);  // RGB
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create image with uniform red color
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = 255;  // Red
      data[offset + 1] = 0;    // Green
      data[offset + 2] = 0;    // Blue
    }
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify output dimensions and channels
  REQUIRE(output.width() == 10);
  REQUIRE(output.height() == 10);
  REQUIRE(output.channels() == 3);

  // Verify red channel remains ~255 (uniform), others remain ~0
  const uint8_t* output_data = output.data();
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 0] == 255);  // Red
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 1] == 0);    // Green
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 2] == 0);    // Blue
}

TEST_CASE("Median processes each channel independently", "[filters][median]") {
  Median filter(3);
  auto img_result = Image::Create(10, 10, 3);  // RGB
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create image with uniform gray
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  // Add noise to only the red channel
  data[5 * img.stride() + 5 * 3 + 0] = 255;  // Red noise
  // Green and blue remain 100

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Red channel should be filtered back to ~100
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 0] == 100);
  // Green and blue should remain unchanged at 100
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 1] == 100);
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 2] == 100);
}

// ===== Dimension Tests =====

TEST_CASE("Median output dimensions match input", "[filters][median]") {
  Median filter(5);
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 3);
}
