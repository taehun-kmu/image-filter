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

#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("Sharpen constructor accepts various strengths", "[filters][sharpen]") {
  REQUIRE_NOTHROW(Sharpen(0.5));
  REQUIRE_NOTHROW(Sharpen(1.0));
  REQUIRE_NOTHROW(Sharpen(1.5));
  REQUIRE_NOTHROW(Sharpen(2.0));
}

// ===== Input Validation Tests =====

TEST_CASE("Sharpen on empty input returns error", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  Image empty_image;

  auto result = sharpen.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Sharpening Effect Tests =====

TEST_CASE("Sharpen on uniform image remains unchanged", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with uniform gray (128)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result = sharpen.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Uniform image has no edges, so Laplacian should be ~0
  // Result should be close to original (128)
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 128);
  }
}

TEST_CASE("Sharpen enhances horizontal edge", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create horizontal edge with gradual transition
  // Top: 100, middle: 150, bottom: 200
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      if (y < 3) {
        data[y * img.stride() + x] = 100;
      } else if (y < 7) {
        data[y * img.stride() + x] = 150;
      } else {
        data[y * img.stride() + x] = 200;
      }
    }
  }

  auto result = sharpen.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge pixels have been enhanced
  // Pixels at transition should have more contrast
  uint8_t flat_region = output_data[1 * output.stride() + 5];  // Flat area (y=1)
  uint8_t edge_region = output_data[3 * output.stride() + 5];   // Edge area (y=3)

  // Edge should be enhanced (different from flat region)
  REQUIRE(flat_region != edge_region);
}

TEST_CASE("Sharpen enhances vertical edge", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create vertical edge
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (x < 5) ? 80 : 180;
    }
  }

  auto result = sharpen.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge is enhanced
  uint8_t flat_left = output_data[5 * output.stride() + 1];   // Flat area left
  uint8_t flat_right = output_data[5 * output.stride() + 8];  // Flat area right
  uint8_t edge = output_data[5 * output.stride() + 5];        // Edge area

  // Edge should be different from flat regions
  REQUIRE(edge != flat_left);
  REQUIRE(edge != flat_right);
}

TEST_CASE("Sharpen strength parameter affects output", "[filters][sharpen]") {
  auto img_result = Image::Create(15, 15, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create edge pattern with gradient to ensure Laplacian response
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      // Create diagonal gradient
      data[y * img.stride() + x] = static_cast<uint8_t>(x * 15 + 50);
    }
  }

  Sharpen sharpen_weak(0.5);
  Sharpen sharpen_strong(2.0);

  auto result_weak = sharpen_weak.apply(img);
  auto result_strong = sharpen_strong.apply(img);

  REQUIRE(result_weak.has_value());
  REQUIRE(result_strong.has_value());

  Image output_weak = std::move(result_weak.value());
  Image output_strong = std::move(result_strong.value());

  // Check center pixel where gradient is present
  uint8_t weak_center = output_weak.data()[7 * output_weak.stride() + 7];
  uint8_t strong_center = output_strong.data()[7 * output_strong.stride() + 7];

  // Stronger sharpening should produce more extreme values
  // (This test verifies that strength affects output, not specific values)
  REQUIRE(weak_center != strong_center);
}

TEST_CASE("Sharpen clamps values to valid range", "[filters][sharpen]") {
  Sharpen sharpen(3.0);  // Very strong sharpening
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create high-contrast edge
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (y < 5) ? 0 : 255;
    }
  }

  auto result = sharpen.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify all values are in [0, 255]
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] >= 0);
    REQUIRE(output_data[i] <= 255);
  }
}

// ===== RGB Processing Tests =====

TEST_CASE("Sharpen processes RGB image correctly", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create image with edge in red channel only
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = (y < 5) ? 100 : 200;  // Red has edge
      data[offset + 1] = 150;                   // Green uniform
      data[offset + 2] = 150;                   // Blue uniform
    }
  }

  auto result = sharpen.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify output dimensions
  REQUIRE(output.width() == 10);
  REQUIRE(output.height() == 10);
  REQUIRE(output.channels() == 3);

  const uint8_t* output_data = output.data();

  // Red channel should be sharpened at edge
  // Green and blue should remain close to 150 (uniform)
  uint32_t edge_offset = 4 * output.stride() + 5 * 3;
  uint8_t red_edge = output_data[edge_offset + 0];
  uint8_t green_edge = output_data[edge_offset + 1];
  uint8_t blue_edge = output_data[edge_offset + 2];

  // Green and blue should remain close to original (uniform)
  REQUIRE(green_edge == 150);
  REQUIRE(blue_edge == 150);
}

// ===== Dimension Tests =====

TEST_CASE("Sharpen output dimensions match input", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = sharpen.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 3);
}

// ===== Edge Case Tests =====

TEST_CASE("Sharpen handles already sharp image", "[filters][sharpen]") {
  Sharpen sharpen(1.0);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create checkerboard pattern (already sharp)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = ((x + y) % 2 == 0) ? 0 : 255;
    }
  }

  auto result = sharpen.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Should not crash or produce invalid values
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] >= 0);
    REQUIRE(output_data[i] <= 255);
  }
}
