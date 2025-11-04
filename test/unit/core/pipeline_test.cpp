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

#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/box_blur.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// Mock filter that always succeeds and returns a copy of the input
class IdentityFilter : public IFilter {
 public:
  Result<Image> apply(const Image& input) const override {
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return output_result;
    }
    Image output = std::move(output_result.value());
    std::memcpy(output.data(), input.data(), input.size());
    return Result<Image>(std::move(output));
  }
};

// Mock filter that always fails
class FailingFilter : public IFilter {
 public:
  Result<Image> apply(const Image& /*input*/) const override {
    return Result<Image>(Error(
        ErrorCode::kOperationFailed,
        "FailingFilter always fails"));
  }
};

// Mock filter that increments all pixel values by 1
class IncrementFilter : public IFilter {
 public:
  Result<Image> apply(const Image& input) const override {
    auto output_result = Image::Create(input.width(), input.height(), input.channels());
    if (!output_result.has_value()) {
      return output_result;
    }
    Image output = std::move(output_result.value());

    const uint8_t* input_data = input.data();
    uint8_t* output_data = output.data();

    for (size_t i = 0; i < input.size(); ++i) {
      output_data[i] = static_cast<uint8_t>(input_data[i] + 1);
    }

    return Result<Image>(std::move(output));
  }
};

TEST_CASE("Pipeline construction", "[pipeline]") {
  SECTION("Default construction creates empty pipeline") {
    Pipeline pipeline;
    REQUIRE(pipeline.empty());
    REQUIRE(pipeline.size() == 0);
  }
}

TEST_CASE("Pipeline::addFilter", "[pipeline]") {
  SECTION("Adding single filter increases size") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<IdentityFilter>());
    REQUIRE(pipeline.size() == 1);
    REQUIRE_FALSE(pipeline.empty());
  }

  SECTION("Adding multiple filters increases size correctly") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<IdentityFilter>());
    pipeline.addFilter(std::make_unique<IdentityFilter>());
    pipeline.addFilter(std::make_unique<IdentityFilter>());
    REQUIRE(pipeline.size() == 3);
  }
}

TEST_CASE("Pipeline::apply with empty pipeline", "[pipeline]") {
  Pipeline pipeline;

  auto input_result = Image::Create(10, 10, 3);
  REQUIRE(input_result.has_value());
  Image input = std::move(input_result.value());

  SECTION("Empty pipeline returns error") {
    auto result = pipeline.apply(input);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Pipeline::apply with empty input", "[pipeline]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IdentityFilter>());

  Image empty_input;

  SECTION("Empty input returns error") {
    auto result = pipeline.apply(empty_input);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Pipeline::apply with single filter", "[pipeline]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IdentityFilter>());

  auto input_result = Image::Create(10, 10, 3);
  REQUIRE(input_result.has_value());
  Image input = std::move(input_result.value());

  // Fill input with test pattern
  uint8_t* input_data = input.data();
  for (size_t i = 0; i < input.size(); ++i) {
    input_data[i] = static_cast<uint8_t>(i % 256);
  }

  SECTION("Single identity filter returns copy of input") {
    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    REQUIRE(output.width() == input.width());
    REQUIRE(output.height() == input.height());
    REQUIRE(output.channels() == input.channels());

    // Verify data is copied correctly
    for (size_t i = 0; i < input.size(); ++i) {
      REQUIRE(output.data()[i] == input.data()[i]);
    }
  }
}

TEST_CASE("Pipeline::apply with multiple filters", "[pipeline]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IncrementFilter>());
  pipeline.addFilter(std::make_unique<IncrementFilter>());
  pipeline.addFilter(std::make_unique<IncrementFilter>());

  auto input_result = Image::Create(5, 5, 1);
  REQUIRE(input_result.has_value());
  Image input = std::move(input_result.value());

  // Fill input with zeros
  std::memset(input.data(), 0, input.size());

  SECTION("Filters are applied sequentially") {
    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();

    // Each IncrementFilter adds 1, so with 3 filters, output should be 3
    for (size_t i = 0; i < output.size(); ++i) {
      REQUIRE(output.data()[i] == 3);
    }
  }
}

TEST_CASE("Pipeline::apply error propagation", "[pipeline]") {
  SECTION("Error in first filter stops pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<FailingFilter>());
    pipeline.addFilter(std::make_unique<IncrementFilter>());

    auto input_result = Image::Create(5, 5, 1);
    REQUIRE(input_result.has_value());
    Image input = std::move(input_result.value());

    auto result = pipeline.apply(input);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kOperationFailed);
  }

  SECTION("Error in middle filter stops pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<IncrementFilter>());
    pipeline.addFilter(std::make_unique<FailingFilter>());
    pipeline.addFilter(std::make_unique<IncrementFilter>());

    auto input_result = Image::Create(5, 5, 1);
    REQUIRE(input_result.has_value());
    Image input = std::move(input_result.value());

    auto result = pipeline.apply(input);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kOperationFailed);
  }

  SECTION("Error in last filter stops pipeline") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<IncrementFilter>());
    pipeline.addFilter(std::make_unique<IncrementFilter>());
    pipeline.addFilter(std::make_unique<FailingFilter>());

    auto input_result = Image::Create(5, 5, 1);
    REQUIRE(input_result.has_value());
    Image input = std::move(input_result.value());

    auto result = pipeline.apply(input);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kOperationFailed);
  }
}

TEST_CASE("Pipeline integration with real filters", "[pipeline][integration]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<Grayscale>());
  pipeline.addFilter(std::make_unique<BoxBlur>(3));

  // Create a simple RGB test image
  auto input_result = Image::Create(10, 10, 3);
  REQUIRE(input_result.has_value());
  Image input = std::move(input_result.value());

  // Fill with test pattern
  uint8_t* input_data = input.data();
  for (size_t i = 0; i < input.size(); ++i) {
    input_data[i] = static_cast<uint8_t>((i * 37) % 256);
  }

  SECTION("Real filters work in pipeline") {
    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    const Image& output = result.value();
    // Grayscale converts to 1 channel, then blur maintains it
    REQUIRE(output.channels() == 1);
    REQUIRE(output.width() == input.width());
    REQUIRE(output.height() == input.height());
  }
}

TEST_CASE("Pipeline const-correctness", "[pipeline]") {
  Pipeline pipeline;
  pipeline.addFilter(std::make_unique<IdentityFilter>());

  auto input_result = Image::Create(5, 5, 1);
  REQUIRE(input_result.has_value());
  Image input = std::move(input_result.value());

  // Fill with test data
  std::memset(input.data(), 42, input.size());

  // Store original data for comparison
  std::vector<uint8_t> original_data(input.data(), input.data() + input.size());

  SECTION("Input image is not modified by apply") {
    auto result = pipeline.apply(input);
    REQUIRE(result.has_value());

    // Verify input is unchanged
    for (size_t i = 0; i < input.size(); ++i) {
      REQUIRE(input.data()[i] == original_data[i]);
    }
  }
}

TEST_CASE("Pipeline move semantics", "[pipeline]") {
  SECTION("Pipeline can be moved") {
    Pipeline pipeline1;
    pipeline1.addFilter(std::make_unique<IncrementFilter>());
    pipeline1.addFilter(std::make_unique<IncrementFilter>());

    REQUIRE(pipeline1.size() == 2);

    // Move construct
    Pipeline pipeline2 = std::move(pipeline1);
    REQUIRE(pipeline2.size() == 2);

    // Verify moved pipeline works
    auto input_result = Image::Create(5, 5, 1);
    REQUIRE(input_result.has_value());
    Image input = std::move(input_result.value());
    std::memset(input.data(), 0, input.size());

    auto result = pipeline2.apply(input);
    REQUIRE(result.has_value());
    REQUIRE(result.value().data()[0] == 2);  // Two increments
  }
}
