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
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

#include <cmath>

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("GaussianBlur constructor accepts valid parameters", "[filters][gaussian_blur]") {
  REQUIRE_NOTHROW(GaussianBlur(3, 0.5));
  REQUIRE_NOTHROW(GaussianBlur(5, 1.0));
  REQUIRE_NOTHROW(GaussianBlur(7, 2.0));
  REQUIRE_NOTHROW(GaussianBlur(9, 3.0));
}

TEST_CASE("GaussianBlur with even kernel size returns error", "[filters][gaussian_blur]") {
  GaussianBlur blur(4, 1.0);  // Even kernel size
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = blur.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("GaussianBlur with kernel size less than 3 returns error", "[filters][gaussian_blur]") {
  GaussianBlur blur(1, 1.0);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = blur.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("GaussianBlur with zero sigma returns error", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, 0.0);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = blur.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("GaussianBlur with negative sigma returns error", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, -1.0);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = blur.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Input Validation Tests =====

TEST_CASE("GaussianBlur on empty input returns error", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, 1.0);
  Image empty_image;

  auto result = blur.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Blur Effect Tests =====

TEST_CASE("GaussianBlur on uniform image remains unchanged", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, 1.0);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with uniform gray (128, 128, 128)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result = blur.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify all pixels remain approximately 128 (within rounding tolerance)
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(std::abs(static_cast<int>(output_data[i]) - 128) <= 1);
  }
}

TEST_CASE("GaussianBlur blurs horizontal edge", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, 1.0);
  auto img_result = Image::Create(10, 10, 1);  // Grayscale
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create sharp horizontal edge: top half black (0), bottom half white (255)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (y < 5) ? 0 : 255;
    }
  }

  auto result = blur.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge is blurred (pixels near y=5 should have intermediate values)
  // Row 4 (before edge): should have intermediate values due to blur
  uint8_t row4_pixel = output_data[4 * output.stride() + 5];
  REQUIRE(row4_pixel < 200);  // Not pure white
  REQUIRE(row4_pixel > 50);   // Not pure black

  // Row 5 (at edge): should be intermediate
  uint8_t row5_pixel = output_data[5 * output.stride() + 5];
  REQUIRE(row5_pixel < 200);
  REQUIRE(row5_pixel > 50);
}

TEST_CASE("GaussianBlur blurs vertical edge", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, 1.0);
  auto img_result = Image::Create(10, 10, 1);  // Grayscale
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create sharp vertical edge: left half black (0), right half white (255)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (x < 5) ? 0 : 255;
    }
  }

  auto result = blur.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge is blurred (pixels near x=5 should have intermediate values)
  uint8_t edge_pixel = output_data[5 * output.stride() + 4];
  REQUIRE(edge_pixel < 200);
  REQUIRE(edge_pixel > 50);
}

// ===== Gaussian Distribution Tests =====

TEST_CASE("GaussianBlur larger sigma produces stronger blur", "[filters][gaussian_blur]") {
  auto img_result = Image::Create(20, 20, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create a single white pixel in black background
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 0;
  }
  data[10 * img.stride() + 10] = 255;  // Center pixel white

  // Apply different blur strengths with same kernel size
  GaussianBlur blur_small(5, 0.5);
  GaussianBlur blur_large(5, 2.0);

  auto result_small = blur_small.apply(img);
  auto result_large = blur_large.apply(img);

  REQUIRE(result_small.has_value());
  REQUIRE(result_large.has_value());

  Image output_small = std::move(result_small.value());
  Image output_large = std::move(result_large.value());

  // Larger sigma should spread brightness more
  // Check pixel at (10, 10) - center should be less bright with larger sigma
  uint8_t center_small = output_small.data()[10 * output_small.stride() + 10];
  uint8_t center_large = output_large.data()[10 * output_large.stride() + 10];

  // Both should have reduced brightness from original 255
  REQUIRE(center_small < 255);
  REQUIRE(center_large < 255);
  REQUIRE(center_large < center_small);  // Larger sigma spreads more, so center is dimmer
}

TEST_CASE("GaussianBlur produces smooth falloff", "[filters][gaussian_blur]") {
  GaussianBlur blur(7, 1.5);
  auto img_result = Image::Create(20, 20, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create a single white pixel in black background
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 0;
  }
  data[10 * img.stride() + 10] = 255;  // Center pixel white

  auto result = blur.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that falloff is smooth (values decrease monotonically from center)
  uint8_t center = output_data[10 * output.stride() + 10];
  uint8_t one_away = output_data[10 * output.stride() + 11];
  uint8_t two_away = output_data[10 * output.stride() + 12];

  // Values should decrease as we move away from center
  REQUIRE(center > one_away);
  REQUIRE(one_away > two_away);
  REQUIRE(two_away > 0);  // But not completely black due to Gaussian spread
}

// ===== RGB Processing Tests =====

TEST_CASE("GaussianBlur processes RGB image correctly", "[filters][gaussian_blur]") {
  GaussianBlur blur(5, 1.0);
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

  auto result = blur.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify output dimensions and channels
  REQUIRE(output.width() == 10);
  REQUIRE(output.height() == 10);
  REQUIRE(output.channels() == 3);

  // Verify red channel remains ~255 (uniform), others remain ~0
  const uint8_t* output_data = output.data();
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 0] >= 250);  // Red
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 1] <= 5);    // Green
  REQUIRE(output_data[5 * output.stride() + 5 * 3 + 2] <= 5);    // Blue
}

// ===== Dimension Tests =====

TEST_CASE("GaussianBlur output dimensions match input", "[filters][gaussian_blur]") {
  GaussianBlur blur(7, 1.5);
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = blur.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 3);
}
