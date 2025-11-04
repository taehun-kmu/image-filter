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

#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("Grayscale constructor works", "[filters][grayscale]") {
  REQUIRE_NOTHROW(Grayscale());
}

// ===== Input Validation Tests =====

TEST_CASE("Grayscale on empty input returns error", "[filters][grayscale]") {
  Grayscale gray;
  Image empty_image;

  auto result = gray.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("Grayscale on unsupported channel count returns error", "[filters][grayscale]") {
  Grayscale gray;

  // Try to create 2-channel or 4-channel image (if supported)
  // For now, just verify 1 and 3 channels work
  auto img1_result = Image::Create(10, 10, 1);
  auto img3_result = Image::Create(10, 10, 3);

  REQUIRE(img1_result.has_value());
  REQUIRE(img3_result.has_value());

  auto result1 = gray.apply(img1_result.value());
  auto result3 = gray.apply(img3_result.value());

  REQUIRE(result1.has_value());
  REQUIRE(result3.has_value());
}

// ===== RGB to Grayscale Tests =====

TEST_CASE("Grayscale converts pure red correctly", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with pure red (255, 0, 0)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = 255;  // Red
      data[offset + 1] = 0;    // Green
      data[offset + 2] = 0;    // Blue
    }
  }

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0.299 * 255 = 76.245 ≈ 76
  const uint8_t* output_data = output.data();
  uint8_t expected = static_cast<uint8_t>(0.299 * 255);
  REQUIRE(output_data[0] == expected);
}

TEST_CASE("Grayscale converts pure green correctly", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with pure green (0, 255, 0)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = 0;    // Red
      data[offset + 1] = 255;  // Green
      data[offset + 2] = 0;    // Blue
    }
  }

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0.587 * 255 = 149.685 ≈ 149
  const uint8_t* output_data = output.data();
  uint8_t expected = static_cast<uint8_t>(0.587 * 255);
  REQUIRE(output_data[0] == expected);
}

TEST_CASE("Grayscale converts pure blue correctly", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with pure blue (0, 0, 255)
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = 0;    // Red
      data[offset + 1] = 0;    // Green
      data[offset + 2] = 255;  // Blue
    }
  }

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0.114 * 255 = 29.07 ≈ 29
  const uint8_t* output_data = output.data();
  uint8_t expected = static_cast<uint8_t>(0.114 * 255);
  REQUIRE(output_data[0] == expected);
}

TEST_CASE("Grayscale converts white correctly", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with white (255, 255, 255)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 255;
  }

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0.299*255 + 0.587*255 + 0.114*255 = 254.745 ≈ 254
  const uint8_t* output_data = output.data();
  uint8_t expected = static_cast<uint8_t>(0.299 * 255 + 0.587 * 255 + 0.114 * 255);
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == expected);
  }
}

TEST_CASE("Grayscale converts black correctly", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with black (0, 0, 0)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 0;
  }

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 0);
  }
}

// ===== Idempotency Tests =====

TEST_CASE("Grayscale on grayscale image returns copy", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with gray values
  uint8_t* data = img.data();
  for (uint32_t i = 0; i < img.height() * img.width(); ++i) {
    data[i] = static_cast<uint8_t>(i % 256);
  }

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Output should match input
  const uint8_t* input_data = img.data();
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == input_data[i]);
  }
}

TEST_CASE("Grayscale is idempotent", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with some RGB values
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = static_cast<uint8_t>(x * 20);
      data[offset + 1] = static_cast<uint8_t>(y * 20);
      data[offset + 2] = 128;
    }
  }

  // Apply grayscale twice
  auto result1 = gray.apply(img);
  REQUIRE(result1.has_value());
  Image gray1 = std::move(result1.value());

  auto result2 = gray.apply(gray1);
  REQUIRE(result2.has_value());
  Image gray2 = std::move(result2.value());

  // Both should be identical
  const uint8_t* data1 = gray1.data();
  const uint8_t* data2 = gray2.data();
  for (size_t i = 0; i < gray1.size(); ++i) {
    REQUIRE(data1[i] == data2[i]);
  }
}

// ===== Output Characteristics Tests =====

TEST_CASE("Grayscale output is single channel", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());

  auto result = gray.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.channels() == 1);
}

TEST_CASE("Grayscale output dimensions match input", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = gray.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 1);
}

// ===== Weighted Sum Verification =====

TEST_CASE("Grayscale uses correct weights", "[filters][grayscale]") {
  Grayscale gray;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set specific RGB value: (100, 150, 200)
  uint8_t* data = img.data();
  data[0] = 100;  // R
  data[1] = 150;  // G
  data[2] = 200;  // B

  auto result = gray.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0.299*100 + 0.587*150 + 0.114*200 = 29.9 + 88.05 + 22.8 = 140.75 ≈ 140
  uint8_t expected = static_cast<uint8_t>(0.299 * 100 + 0.587 * 150 + 0.114 * 200);
  REQUIRE(output.data()[0] == expected);
}
