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

#include "imagefilter/core/image.hpp"

using namespace imagefilter::core;

// ===== Construction Tests =====

TEST_CASE("Image default construction creates empty image", "[image][core]") {
  // Arrange & Act
  Image image;

  // Assert
  REQUIRE(image.empty());
  REQUIRE(image.width() == 0);
  REQUIRE(image.height() == 0);
  REQUIRE(image.channels() == 0);
  REQUIRE(image.stride() == 0);
  REQUIRE(image.size() == 0);
  REQUIRE(image.data() == nullptr);
}

TEST_CASE("Image factory creates valid RGB image", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(640, 480, 3);

  // Assert
  REQUIRE(result.has_value());
  Image& image = result.value();
  REQUIRE(!image.empty());
  REQUIRE(image.width() == 640);
  REQUIRE(image.height() == 480);
  REQUIRE(image.channels() == 3);
  REQUIRE(image.stride() == 640 * 3);
  REQUIRE(image.size() == 640 * 3 * 480);
  REQUIRE(image.data() != nullptr);
}

TEST_CASE("Image factory creates valid Grayscale image", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(1280, 720, 1);

  // Assert
  REQUIRE(result.has_value());
  Image& image = result.value();
  REQUIRE(!image.empty());
  REQUIRE(image.width() == 1280);
  REQUIRE(image.height() == 720);
  REQUIRE(image.channels() == 1);
  REQUIRE(image.stride() == 1280);
  REQUIRE(image.size() == 1280 * 720);
  REQUIRE(image.data() != nullptr);
}

TEST_CASE("Image factory returns error for zero width", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(0, 480, 3);

  // Assert
  REQUIRE(!result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidImageDimensions);
}

TEST_CASE("Image factory returns error for zero height", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(640, 0, 3);

  // Assert
  REQUIRE(!result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidImageDimensions);
}

TEST_CASE("Image factory returns error for zero channels", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(640, 480, 0);

  // Assert
  REQUIRE(!result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidImageDimensions);
}

TEST_CASE("Image factory returns error for invalid channel count", "[image][core]") {
  // Arrange & Act
  auto result1 = Image::Create(640, 480, 2);
  auto result2 = Image::Create(640, 480, 4);

  // Assert
  REQUIRE(!result1.has_value());
  REQUIRE(result1.error().code() == ErrorCode::kInvalidImageDimensions);
  REQUIRE(!result2.has_value());
  REQUIRE(result2.error().code() == ErrorCode::kInvalidImageDimensions);
}

TEST_CASE("Image memory is zero-initialized", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(10, 10, 3);
  REQUIRE(result.has_value());
  Image& image = result.value();

  // Assert
  const uint8_t* data = image.data();
  for (size_t i = 0; i < image.size(); ++i) {
    REQUIRE(data[i] == 0);
  }
}

TEST_CASE("Image memory is 64-byte aligned", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(100, 100, 3);
  REQUIRE(result.has_value());
  Image& image = result.value();

  // Assert
  const auto addr = reinterpret_cast<uintptr_t>(image.data());
  REQUIRE(addr % 64 == 0);
}

// ===== Move Semantics Tests =====

TEST_CASE("Image move construction transfers ownership", "[image][core]") {
  // Arrange
  auto result = Image::Create(640, 480, 3);
  REQUIRE(result.has_value());
  Image original = std::move(result.value());
  const uint8_t* original_data = original.data();

  // Act
  Image moved(std::move(original));

  // Assert - moved object has data
  REQUIRE(!moved.empty());
  REQUIRE(moved.width() == 640);
  REQUIRE(moved.height() == 480);
  REQUIRE(moved.channels() == 3);
  REQUIRE(moved.data() == original_data);

  // Assert - original object is empty
  REQUIRE(original.empty());
  REQUIRE(original.width() == 0);
  REQUIRE(original.height() == 0);
  REQUIRE(original.channels() == 0);
  REQUIRE(original.data() == nullptr);
}

TEST_CASE("Image move assignment transfers ownership", "[image][core]") {
  // Arrange
  auto result = Image::Create(640, 480, 3);
  REQUIRE(result.has_value());
  Image original = std::move(result.value());
  const uint8_t* original_data = original.data();
  Image target;

  // Act
  target = std::move(original);

  // Assert - target has data
  REQUIRE(!target.empty());
  REQUIRE(target.width() == 640);
  REQUIRE(target.height() == 480);
  REQUIRE(target.channels() == 3);
  REQUIRE(target.data() == original_data);

  // Assert - original is empty
  REQUIRE(original.empty());
  REQUIRE(original.data() == nullptr);
}

TEST_CASE("Image move assignment to self is safe", "[image][core]") {
  // Arrange
  auto result = Image::Create(640, 480, 3);
  REQUIRE(result.has_value());
  Image image = std::move(result.value());
  const uint8_t* original_data = image.data();

  // Act
  image = std::move(image);

  // Assert - image unchanged
  REQUIRE(!image.empty());
  REQUIRE(image.width() == 640);
  REQUIRE(image.height() == 480);
  REQUIRE(image.data() == original_data);
}

TEST_CASE("Image move assignment replaces existing data", "[image][core]") {
  // Arrange
  auto target_result = Image::Create(320, 240, 1);
  auto source_result = Image::Create(640, 480, 3);
  REQUIRE(target_result.has_value());
  REQUIRE(source_result.has_value());
  Image target = std::move(target_result.value());
  Image source = std::move(source_result.value());
  const uint8_t* source_data = source.data();

  // Act
  target = std::move(source);

  // Assert - target has source's data
  REQUIRE(target.width() == 640);
  REQUIRE(target.height() == 480);
  REQUIRE(target.channels() == 3);
  REQUIRE(target.data() == source_data);
}

// ===== Data Access Tests =====

TEST_CASE("Image provides mutable data access", "[image][core]") {
  // Arrange
  auto result = Image::Create(10, 10, 1);
  REQUIRE(result.has_value());
  Image& image = result.value();

  // Act
  uint8_t* data = image.data();
  data[0] = 255;

  // Assert
  REQUIRE(image.data()[0] == 255);
}

TEST_CASE("Image provides const data access", "[image][core]") {
  // Arrange
  auto result = Image::Create(10, 10, 1);
  REQUIRE(result.has_value());
  Image& image = result.value();
  uint8_t* data = image.data();
  data[0] = 128;

  // Act
  const Image& const_image = image;
  const uint8_t* const_data = const_image.data();

  // Assert
  REQUIRE(const_data[0] == 128);
}

// ===== Metadata Tests =====

TEST_CASE("Image stride calculation for RGB", "[image][core]") {
  // Arrange
  const uint32_t kWidth = 100;
  const uint32_t kChannels = 3;

  // Act
  auto result = Image::Create(kWidth, 100, kChannels);
  REQUIRE(result.has_value());
  Image& image = result.value();

  // Assert
  REQUIRE(image.stride() == kWidth * kChannels);
}

TEST_CASE("Image size calculation", "[image][core]") {
  // Arrange
  const uint32_t kWidth = 640;
  const uint32_t kHeight = 480;
  const uint32_t kChannels = 3;

  // Act
  auto result = Image::Create(kWidth, kHeight, kChannels);
  REQUIRE(result.has_value());
  Image& image = result.value();

  // Assert
  const size_t kExpectedSize = kWidth * kHeight * kChannels;
  REQUIRE(image.size() == kExpectedSize);
}

TEST_CASE("Image with large dimensions", "[image][core]") {
  // Arrange & Act
  auto result = Image::Create(1920, 1080, 3);
  REQUIRE(result.has_value());
  Image& image = result.value();

  // Assert
  REQUIRE(image.width() == 1920);
  REQUIRE(image.height() == 1080);
  REQUIRE(image.size() == 1920 * 1080 * 3);
  REQUIRE(!image.empty());
}
