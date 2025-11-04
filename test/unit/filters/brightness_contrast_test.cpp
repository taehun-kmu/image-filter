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

#include "imagefilter/filters/brightness_contrast.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("BrightnessContrast constructor accepts valid parameters", "[filters][brightness_contrast]") {
  REQUIRE_NOTHROW(BrightnessContrast(0, 0));
  REQUIRE_NOTHROW(BrightnessContrast(50, 50));
  REQUIRE_NOTHROW(BrightnessContrast(-50, -50));
  REQUIRE_NOTHROW(BrightnessContrast(100, 100));
  REQUIRE_NOTHROW(BrightnessContrast(-100, -100));
}

// ===== Input Validation Tests =====

TEST_CASE("BrightnessContrast on empty input returns error", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(0, 0);
  Image empty_image;

  auto result = adjust.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("BrightnessContrast with out-of-range brightness returns error", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(150, 0);  // brightness > 100
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());

  auto result = adjust.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("BrightnessContrast with out-of-range contrast returns error", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(0, 150);  // contrast > 100
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());

  auto result = adjust.apply(img_result.value());
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Brightness Only Tests =====

TEST_CASE("BrightnessContrast with zero parameters does not change image", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(0, 0);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with gray values
  uint8_t* data = img.data();
  for (uint32_t i = 0; i < img.height() * img.width(); ++i) {
    data[i] = static_cast<uint8_t>(i % 256);
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Output should match input
  const uint8_t* input_data = img.data();
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == input_data[i]);
  }
}

TEST_CASE("BrightnessContrast increases brightness", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(50, 0);  // +50 brightness
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray (100)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 100 + 50 = 150
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 150);
  }
}

TEST_CASE("BrightnessContrast decreases brightness", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(-50, 0);  // -50 brightness
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray (100)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 100 - 50 = 50
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 50);
  }
}

// ===== Contrast Only Tests =====

TEST_CASE("BrightnessContrast increases contrast", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(0, 50);  // +50 contrast (alpha = 1.5)
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray (100)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 1.5 * 100 = 150
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 150);
  }
}

TEST_CASE("BrightnessContrast decreases contrast", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(0, -50);  // -50 contrast (alpha = 0.5)
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray (100)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 0.5 * 100 = 50
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 50);
  }
}

// ===== Combined Tests =====

TEST_CASE("BrightnessContrast applies both brightness and contrast", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(20, 50);  // +20 brightness, +50 contrast (alpha = 1.5)
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray (100)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 1.5 * 100 + 20 = 170
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 170);
  }
}

// ===== Clamping Tests =====

TEST_CASE("BrightnessContrast clamps to maximum value", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(100, 0);  // +100 brightness
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with bright values (200)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 200;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 200 + 100 = 300 -> clamped to 255
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 255);
  }
}

TEST_CASE("BrightnessContrast clamps to minimum value", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(-100, 0);  // -100 brightness
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with dark values (50)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 50;
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: 50 - 100 = -50 -> clamped to 0
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 0);
  }
}

// ===== RGB Processing Tests =====

TEST_CASE("BrightnessContrast processes RGB image correctly", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(50, 0);
  auto img_result = Image::Create(10, 10, 3);  // RGB
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with specific RGB values
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      data[offset + 0] = 100;  // Red
      data[offset + 1] = 150;  // Green
      data[offset + 2] = 200;  // Blue
    }
  }

  auto result = adjust.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify output dimensions
  REQUIRE(output.width() == 10);
  REQUIRE(output.height() == 10);
  REQUIRE(output.channels() == 3);

  // Verify each channel is adjusted independently
  const uint8_t* output_data = output.data();
  REQUIRE(output_data[0] == 150);  // 100 + 50
  REQUIRE(output_data[1] == 200);  // 150 + 50
  REQUIRE(output_data[2] == 250);  // 200 + 50
}

// ===== Dimension Tests =====

TEST_CASE("BrightnessContrast output dimensions match input", "[filters][brightness_contrast]") {
  BrightnessContrast adjust(20, 10);
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = adjust.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 3);
}

// ===== Extreme Value Tests =====

TEST_CASE("BrightnessContrast handles extreme brightness values", "[filters][brightness_contrast]") {
  BrightnessContrast bright(100, 0);
  BrightnessContrast dark(-100, 0);

  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result_bright = bright.apply(img);
  auto result_dark = dark.apply(img);

  REQUIRE(result_bright.has_value());
  REQUIRE(result_dark.has_value());

  // Bright: 128 + 100 = 228
  // Dark: 128 - 100 = 28
  REQUIRE(result_bright.value().data()[0] == 228);
  REQUIRE(result_dark.value().data()[0] == 28);
}

TEST_CASE("BrightnessContrast handles extreme contrast values", "[filters][brightness_contrast]") {
  BrightnessContrast high(0, 100);   // alpha = 2.0
  BrightnessContrast low(0, -100);   // alpha = 0.0

  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with value 100
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 100;
  }

  auto result_high = high.apply(img);
  auto result_low = low.apply(img);

  REQUIRE(result_high.has_value());
  REQUIRE(result_low.has_value());

  // High: 2.0 * 100 = 200
  // Low: 0.0 * 100 = 0
  REQUIRE(result_high.value().data()[0] == 200);
  REQUIRE(result_low.value().data()[0] == 0);
}
