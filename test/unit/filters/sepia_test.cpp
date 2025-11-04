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

#include "imagefilter/filters/sepia.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("Sepia constructor works", "[filters][sepia]") {
  REQUIRE_NOTHROW(Sepia());
}

// ===== Input Validation Tests =====

TEST_CASE("Sepia on empty input returns error", "[filters][sepia]") {
  Sepia sepia;
  Image empty_image;

  auto result = sepia.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== RGB to Sepia Tests =====

TEST_CASE("Sepia transforms pure red correctly", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set pure red (255, 0, 0)
  uint8_t* data = img.data();
  data[0] = 255;  // R
  data[1] = 0;    // G
  data[2] = 0;    // B

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected sepia values:
  // R' = 0.393*255 + 0.769*0 + 0.189*0 = 100.215 ≈ 100
  // G' = 0.349*255 + 0.686*0 + 0.168*0 = 88.995 ≈ 88
  // B' = 0.272*255 + 0.534*0 + 0.131*0 = 69.36 ≈ 69

  const uint8_t* output_data = output.data();
  uint8_t expected_r = static_cast<uint8_t>(0.393 * 255);
  uint8_t expected_g = static_cast<uint8_t>(0.349 * 255);
  uint8_t expected_b = static_cast<uint8_t>(0.272 * 255);

  REQUIRE(output_data[0] == expected_r);
  REQUIRE(output_data[1] == expected_g);
  REQUIRE(output_data[2] == expected_b);
}

TEST_CASE("Sepia transforms pure green correctly", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set pure green (0, 255, 0)
  uint8_t* data = img.data();
  data[0] = 0;    // R
  data[1] = 255;  // G
  data[2] = 0;    // B

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected sepia values:
  // R' = 0.393*0 + 0.769*255 + 0.189*0 = 196.095 ≈ 196
  // G' = 0.349*0 + 0.686*255 + 0.168*0 = 174.93 ≈ 174
  // B' = 0.272*0 + 0.534*255 + 0.131*0 = 136.17 ≈ 136

  const uint8_t* output_data = output.data();
  uint8_t expected_r = static_cast<uint8_t>(0.769 * 255);
  uint8_t expected_g = static_cast<uint8_t>(0.686 * 255);
  uint8_t expected_b = static_cast<uint8_t>(0.534 * 255);

  REQUIRE(output_data[0] == expected_r);
  REQUIRE(output_data[1] == expected_g);
  REQUIRE(output_data[2] == expected_b);
}

TEST_CASE("Sepia transforms pure blue correctly", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set pure blue (0, 0, 255)
  uint8_t* data = img.data();
  data[0] = 0;    // R
  data[1] = 0;    // G
  data[2] = 255;  // B

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected sepia values:
  // R' = 0.393*0 + 0.769*0 + 0.189*255 = 48.195 ≈ 48
  // G' = 0.349*0 + 0.686*0 + 0.168*255 = 42.84 ≈ 42
  // B' = 0.272*0 + 0.534*0 + 0.131*255 = 33.405 ≈ 33

  const uint8_t* output_data = output.data();
  uint8_t expected_r = static_cast<uint8_t>(0.189 * 255);
  uint8_t expected_g = static_cast<uint8_t>(0.168 * 255);
  uint8_t expected_b = static_cast<uint8_t>(0.131 * 255);

  REQUIRE(output_data[0] == expected_r);
  REQUIRE(output_data[1] == expected_g);
  REQUIRE(output_data[2] == expected_b);
}

TEST_CASE("Sepia transforms white correctly", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set white (255, 255, 255)
  uint8_t* data = img.data();
  data[0] = 255;
  data[1] = 255;
  data[2] = 255;

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected sepia values (sum of all coefficients * 255):
  // R' = (0.393 + 0.769 + 0.189) * 255 = 1.351 * 255 = 344.505 -> clamped to 255
  // G' = (0.349 + 0.686 + 0.168) * 255 = 1.203 * 255 = 306.765 -> clamped to 255
  // B' = (0.272 + 0.534 + 0.131) * 255 = 0.937 * 255 = 238.935 ≈ 238

  const uint8_t* output_data = output.data();
  REQUIRE(output_data[0] == 255);  // Clamped
  REQUIRE(output_data[1] == 255);  // Clamped
  uint8_t expected_b = static_cast<uint8_t>((0.272 + 0.534 + 0.131) * 255);
  REQUIRE(output_data[2] == expected_b);
}

TEST_CASE("Sepia transforms black correctly", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set black (0, 0, 0)
  uint8_t* data = img.data();
  data[0] = 0;
  data[1] = 0;
  data[2] = 0;

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Expected: all zeros
  const uint8_t* output_data = output.data();
  REQUIRE(output_data[0] == 0);
  REQUIRE(output_data[1] == 0);
  REQUIRE(output_data[2] == 0);
}

// ===== Grayscale to Sepia Tests =====

TEST_CASE("Sepia transforms grayscale image correctly", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(10, 10, 1);  // Grayscale
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with mid-gray (128)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Output should be RGB
  REQUIRE(output.channels() == 3);

  // For gray value 128, sepia should apply to (128, 128, 128)
  // R' = (0.393 + 0.769 + 0.189) * 128 = 172.928 ≈ 172
  // G' = (0.349 + 0.686 + 0.168) * 128 = 153.984 ≈ 153
  // B' = (0.272 + 0.534 + 0.131) * 128 = 119.936 ≈ 119

  const uint8_t* output_data = output.data();
  uint8_t expected_r = static_cast<uint8_t>((0.393 + 0.769 + 0.189) * 128);
  uint8_t expected_g = static_cast<uint8_t>((0.349 + 0.686 + 0.168) * 128);
  uint8_t expected_b = static_cast<uint8_t>((0.272 + 0.534 + 0.131) * 128);

  // Check first pixel
  REQUIRE(output_data[0] == expected_r);
  REQUIRE(output_data[1] == expected_g);
  REQUIRE(output_data[2] == expected_b);
}

// ===== Value Range Tests =====

TEST_CASE("Sepia clamps values to valid range", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(10, 10, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with white (will produce values > 255 before clamping)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 255;
  }

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify all values are in [0, 255]
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] >= 0);
    REQUIRE(output_data[i] <= 255);
  }
}

// ===== Output Characteristics Tests =====

TEST_CASE("Sepia output is RGB", "[filters][sepia]") {
  Sepia sepia;

  // Test with RGB input
  auto img_rgb = Image::Create(10, 10, 3);
  REQUIRE(img_rgb.has_value());
  auto result_rgb = sepia.apply(img_rgb.value());
  REQUIRE(result_rgb.has_value());
  REQUIRE(result_rgb.value().channels() == 3);

  // Test with grayscale input
  auto img_gray = Image::Create(10, 10, 1);
  REQUIRE(img_gray.has_value());
  auto result_gray = sepia.apply(img_gray.value());
  REQUIRE(result_gray.has_value());
  REQUIRE(result_gray.value().channels() == 3);
}

TEST_CASE("Sepia output dimensions match input", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = sepia.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 3);
}

// ===== Warm Tone Characteristic Test =====

TEST_CASE("Sepia produces warm tone (red > green > blue)", "[filters][sepia]") {
  Sepia sepia;
  auto img_result = Image::Create(1, 1, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Set mid-gray (128, 128, 128)
  uint8_t* data = img.data();
  data[0] = 128;
  data[1] = 128;
  data[2] = 128;

  auto result = sepia.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();
  uint8_t r = output_data[0];
  uint8_t g = output_data[1];
  uint8_t b = output_data[2];

  // Sepia should produce warm tones: R >= G >= B
  REQUIRE(r >= g);
  REQUIRE(g >= b);
}
