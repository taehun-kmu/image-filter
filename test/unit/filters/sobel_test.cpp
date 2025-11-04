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

#include "imagefilter/filters/sobel.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("Sobel constructor accepts valid parameters", "[filters][sobel]") {
  REQUIRE_NOTHROW(Sobel(false));
  REQUIRE_NOTHROW(Sobel(true));
}

// ===== Input Validation Tests =====

TEST_CASE("Sobel on empty input returns error", "[filters][sobel]") {
  Sobel filter;
  Image empty_image;

  auto result = filter.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Edge Detection Tests =====

TEST_CASE("Sobel on uniform image produces low gradients", "[filters][sobel]") {
  Sobel filter;
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with uniform gray
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Uniform image should have near-zero gradients everywhere except edges due to padding
  const uint8_t* output_data = output.data();
  uint8_t center_pixel = output_data[5 * output.stride() + 5];
  REQUIRE(center_pixel < 10);  // Very low gradient in center
}

TEST_CASE("Sobel detects horizontal edge", "[filters][sobel]") {
  Sobel filter;
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create horizontal edge: top half black, bottom half white
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (y < 5) ? 0 : 255;
    }
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Edge at y=5 should have high gradient
  uint8_t edge_pixel = output_data[5 * output.stride() + 5];
  REQUIRE(edge_pixel > 100);  // Strong edge response

  // Areas away from edge should have low gradient
  uint8_t far_pixel = output_data[2 * output.stride() + 5];
  REQUIRE(far_pixel < 50);
}

TEST_CASE("Sobel detects vertical edge", "[filters][sobel]") {
  Sobel filter;
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create vertical edge: left half black, right half white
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

  // Edge at x=5 should have high gradient
  uint8_t edge_pixel = output_data[5 * output.stride() + 5];
  REQUIRE(edge_pixel > 100);  // Strong edge response
}

TEST_CASE("Sobel detects diagonal edge", "[filters][sobel]") {
  Sobel filter;
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create diagonal edge pattern
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (x + y < 10) ? 0 : 255;
    }
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Output should have 1 channel (magnitude)
  REQUIRE(output.channels() == 1);

  const uint8_t* output_data = output.data();
  uint32_t edge_offset = 5 * output.stride() + 5;

  // Diagonal edge should have high gradient
  REQUIRE(output_data[edge_offset] > 100);
}

// ===== RGB Processing Tests =====

TEST_CASE("Sobel converts RGB to grayscale automatically", "[filters][sobel]") {
  Sobel filter;
  auto img_result = Image::Create(10, 10, 3);  // RGB
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create RGB image with red color
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); i += 3) {
    data[i + 0] = 128;  // Red
    data[i + 1] = 128;  // Green
    data[i + 2] = 128;  // Blue
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Output should be grayscale (1 channel)
  REQUIRE(output.channels() == 1);
  REQUIRE(output.width() == 10);
  REQUIRE(output.height() == 10);
}

// ===== Dimension Tests =====

TEST_CASE("Sobel output dimensions match input", "[filters][sobel]") {
  Sobel filter;
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 1);  // Grayscale output
}
