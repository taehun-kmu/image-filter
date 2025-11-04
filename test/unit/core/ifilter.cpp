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

#include "imagefilter/core/ifilter.hpp"

using namespace imagefilter::core;

// ===== Concrete Filter Implementation for Testing =====

/**
 * @brief Simple identity filter that returns a copy of input.
 */
class IdentityFilter : public IFilter {
 public:
  Result<Image> apply(const Image& input) const override {
    if (input.empty()) {
      return Result<Image>(Error(
          ErrorCode::kInvalidArgument,
          "Input image is empty"
      ));
    }

    // Create a new image with same dimensions
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return Result<Image>(output_result.error());
    }

    Image& output = output_result.value();

    // Copy pixel data
    const uint8_t* src = input.data();
    uint8_t* dst = output.data();
    for (size_t i = 0; i < input.size(); ++i) {
      dst[i] = src[i];
    }

    return Result<Image>(std::move(output));
  }
};

/**
 * @brief Filter that inverts pixel values.
 */
class InvertFilter : public IFilter {
 public:
  Result<Image> apply(const Image& input) const override {
    if (input.empty()) {
      return Result<Image>(Error(
          ErrorCode::kInvalidArgument,
          "Cannot invert empty image"
      ));
    }

    // Create output image
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return Result<Image>(output_result.error());
    }

    Image& output = output_result.value();

    // Invert pixel values
    const uint8_t* src = input.data();
    uint8_t* dst = output.data();
    for (size_t i = 0; i < input.size(); ++i) {
      dst[i] = static_cast<uint8_t>(255 - src[i]);
    }

    return Result<Image>(std::move(output));
  }
};

// ===== Interface Tests =====

TEST_CASE("IFilter can be instantiated through concrete class", "[ifilter][core]") {
  // Arrange & Act
  IdentityFilter filter;

  // Assert - no exception thrown
  REQUIRE(true);
}

TEST_CASE("IFilter apply() returns Result<Image>", "[ifilter][core]") {
  // Arrange
  IdentityFilter filter;
  auto input_result = Image::Create(100, 100, 3);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Act
  Result<Image> result = filter.apply(input);

  // Assert
  REQUIRE(result.has_value());
}

TEST_CASE("IFilter apply() is const method", "[ifilter][core]") {
  // Arrange
  const IdentityFilter filter;  // const filter object
  auto input_result = Image::Create(100, 100, 3);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Act - should compile because apply() is const
  Result<Image> result = filter.apply(input);

  // Assert
  REQUIRE(result.has_value());
}

TEST_CASE("IFilter apply() does not modify input image", "[ifilter][core]") {
  // Arrange
  InvertFilter filter;
  auto input_result = Image::Create(10, 10, 1);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Set input pixels to known values
  uint8_t* input_data = input.data();
  for (size_t i = 0; i < input.size(); ++i) {
    input_data[i] = static_cast<uint8_t>(i % 256);
  }

  // Copy original values for comparison
  std::vector<uint8_t> original_values(input_data, input_data + input.size());

  // Act
  Result<Image> result = filter.apply(input);

  // Assert - input unchanged
  const uint8_t* input_data_after = input.data();
  for (size_t i = 0; i < input.size(); ++i) {
    REQUIRE(input_data_after[i] == original_values[i]);
  }
}

// ===== Concrete Filter Behavior Tests =====

TEST_CASE("IdentityFilter returns copy of input", "[ifilter][core]") {
  // Arrange
  IdentityFilter filter;
  auto input_result = Image::Create(10, 10, 1);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Set input values
  uint8_t* input_data = input.data();
  for (size_t i = 0; i < input.size(); ++i) {
    input_data[i] = static_cast<uint8_t>(i % 256);
  }

  // Act
  Result<Image> result = filter.apply(input);

  // Assert
  REQUIRE(result.has_value());
  const Image& output = result.value();
  REQUIRE(output.width() == input.width());
  REQUIRE(output.height() == input.height());
  REQUIRE(output.channels() == input.channels());

  // Verify pixel values match
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < input.size(); ++i) {
    REQUIRE(output_data[i] == input_data[i]);
  }
}

TEST_CASE("IdentityFilter rejects empty input", "[ifilter][core]") {
  // Arrange
  IdentityFilter filter;
  Image empty_input;

  // Act
  Result<Image> result = filter.apply(empty_input);

  // Assert
  REQUIRE(!result.has_value());
  const Error& error = result.error();
  REQUIRE(error.code() == ErrorCode::kInvalidArgument);
}

TEST_CASE("InvertFilter inverts pixel values", "[ifilter][core]") {
  // Arrange
  InvertFilter filter;
  auto input_result = Image::Create(10, 10, 1);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Set input values
  uint8_t* input_data = input.data();
  input_data[0] = 0;
  input_data[1] = 128;
  input_data[2] = 255;

  // Act
  Result<Image> result = filter.apply(input);

  // Assert
  REQUIRE(result.has_value());
  const uint8_t* output_data = result.value().data();
  REQUIRE(output_data[0] == 255);
  REQUIRE(output_data[1] == 127);
  REQUIRE(output_data[2] == 0);
}

TEST_CASE("InvertFilter rejects empty input", "[ifilter][core]") {
  // Arrange
  InvertFilter filter;
  Image empty_input;

  // Act
  Result<Image> result = filter.apply(empty_input);

  // Assert
  REQUIRE(!result.has_value());
  const Error& error = result.error();
  REQUIRE(error.code() == ErrorCode::kInvalidArgument);
}

// ===== Polymorphism Tests =====

TEST_CASE("IFilter supports polymorphic usage", "[ifilter][core]") {
  // Arrange
  IdentityFilter identity_filter;
  InvertFilter invert_filter;

  IFilter* filter_ptr = &identity_filter;
  auto input_result = Image::Create(10, 10, 1);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Act - call through base class pointer
  Result<Image> result1 = filter_ptr->apply(input);

  filter_ptr = &invert_filter;
  Result<Image> result2 = filter_ptr->apply(input);

  // Assert
  REQUIRE(result1.has_value());
  REQUIRE(result2.has_value());
}

TEST_CASE("IFilter can be stored in containers", "[ifilter][core]") {
  // Arrange
  std::vector<std::unique_ptr<IFilter>> filters;
  filters.push_back(std::make_unique<IdentityFilter>());
  filters.push_back(std::make_unique<InvertFilter>());

  auto input_result = Image::Create(10, 10, 1);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();

  // Act & Assert - apply all filters
  for (const auto& filter : filters) {
    Result<Image> result = filter->apply(input);
    REQUIRE(result.has_value());
  }
}

TEST_CASE("Multiple filters can be applied sequentially", "[ifilter][core]") {
  // Arrange
  IdentityFilter filter1;
  InvertFilter filter2;

  auto input_result = Image::Create(10, 10, 1);
  REQUIRE(input_result.has_value());
  Image& input = input_result.value();
  uint8_t* input_data = input.data();
  input_data[0] = 100;

  // Act - apply filters sequentially
  Result<Image> result1 = filter1.apply(input);
  REQUIRE(result1.has_value());

  Result<Image> result2 = filter2.apply(result1.value());

  // Assert
  REQUIRE(result2.has_value());
  REQUIRE(result2.value().data()[0] == 155);  // 255 - 100
}

TEST_CASE("Filter can process different color spaces", "[ifilter][core]") {
  // Arrange
  IdentityFilter filter;

  auto grayscale_result = Image::Create(100, 100, 1);
  auto rgb_result = Image::Create(100, 100, 3);
  REQUIRE(grayscale_result.has_value());
  REQUIRE(rgb_result.has_value());
  Image& grayscale = grayscale_result.value();
  Image& rgb = rgb_result.value();

  // Act
  Result<Image> result_gray = filter.apply(grayscale);
  Result<Image> result_rgb = filter.apply(rgb);

  // Assert
  REQUIRE(result_gray.has_value());
  REQUIRE(result_rgb.has_value());
  REQUIRE(result_gray.value().channels() == 1);
  REQUIRE(result_rgb.value().channels() == 3);
}

TEST_CASE("Filter can process different resolutions", "[ifilter][core]") {
  // Arrange
  IdentityFilter filter;

  auto small_result = Image::Create(640, 480, 3);
  auto large_result = Image::Create(1280, 720, 3);
  REQUIRE(small_result.has_value());
  REQUIRE(large_result.has_value());
  Image& small = small_result.value();
  Image& large = large_result.value();

  // Act
  Result<Image> result_small = filter.apply(small);
  Result<Image> result_large = filter.apply(large);

  // Assert
  REQUIRE(result_small.has_value());
  REQUIRE(result_large.has_value());
  REQUIRE(result_small.value().width() == 640);
  REQUIRE(result_large.value().width() == 1280);
}
