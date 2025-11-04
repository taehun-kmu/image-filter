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

#include "imagefilter/filters/erosion.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("Erosion filter construction", "[erosion]") {
  SECTION("Default constructor") {
    REQUIRE_NOTHROW(Erosion());
  }

  SECTION("Constructor with custom kernel size") {
    REQUIRE_NOTHROW(Erosion(5));
  }

  SECTION("Constructor with shape") {
    REQUIRE_NOTHROW(Erosion(3, Erosion::Shape::Rect));
    REQUIRE_NOTHROW(Erosion(3, Erosion::Shape::Circle));
    REQUIRE_NOTHROW(Erosion(3, Erosion::Shape::Cross));
  }
}

TEST_CASE("Erosion filter validates input", "[erosion]") {
  Erosion filter;

  SECTION("Rejects empty image") {
    Image empty;
    auto result = filter.apply(empty);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("Rejects even kernel size") {
    Erosion invalid(4);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());

    auto result = invalid.apply(img_result.value());
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("Rejects kernel size < 3") {
    Erosion invalid(1);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());

    auto result = invalid.apply(img_result.value());
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Erosion filter on binary image", "[erosion]") {
  SECTION("Erodes white square on black background") {
    Erosion filter(3, Erosion::Shape::Rect);

    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    // Create white square (3,3) to (7,7)
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Square should be eroded (smaller)
    // Center should still be white
    REQUIRE(out_data[5 * output.stride() + 5] == 255);

    // Corners and edges should be eroded away
    REQUIRE(out_data[3 * output.stride() + 3] == 0);  // Top-left corner
    REQUIRE(out_data[6 * output.stride() + 6] == 0);  // Bottom-right corner
  }

  SECTION("Removes small objects") {
    Erosion filter(3, Erosion::Shape::Rect);

    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    // Create small white dot (single pixel)
    data[5 * img.stride() + 5] = 255;

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Single pixel should be eroded away completely
    REQUIRE(out_data[5 * output.stride() + 5] == 0);
  }
}

TEST_CASE("Erosion filter shape tests", "[erosion]") {
  SECTION("Rectangular shape") {
    Erosion filter(3, Erosion::Shape::Rect);

    auto img_result = Image::Create(7, 7, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 49, 255);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 7);
    REQUIRE(result.value().height() == 7);
  }

  SECTION("Circular shape") {
    Erosion filter(3, Erosion::Shape::Circle);

    auto img_result = Image::Create(7, 7, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 49, 255);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 7);
    REQUIRE(result.value().height() == 7);
  }

  SECTION("Cross shape") {
    Erosion filter(3, Erosion::Shape::Cross);

    auto img_result = Image::Create(7, 7, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 49, 255);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 7);
    REQUIRE(result.value().height() == 7);
  }
}

TEST_CASE("Erosion filter on grayscale image", "[erosion]") {
  Erosion filter(3, Erosion::Shape::Rect);

  SECTION("Computes minimum in neighborhood") {
    auto img_result = Image::Create(5, 5, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    for (uint32_t i = 0; i < 25; ++i) {
      data[i] = 200;
    }

    // Set center pixel to lower value
    data[2 * img.stride() + 2] = 100;

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Neighbors of center should be eroded to minimum value
    REQUIRE(out_data[2 * output.stride() + 2] == 100);
    REQUIRE(out_data[2 * output.stride() + 1] == 100);  // Left neighbor
    REQUIRE(out_data[2 * output.stride() + 3] == 100);  // Right neighbor
  }
}

TEST_CASE("Erosion filter on RGB image", "[erosion]") {
  Erosion filter(3, Erosion::Shape::Rect);

  SECTION("Processes each channel independently") {
    auto img_result = Image::Create(5, 5, 3);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 75, 255);

    // Set center pixel to different colors per channel
    uint32_t center = 2 * img.stride() + 2 * 3;
    data[center + 0] = 100;  // R
    data[center + 1] = 150;  // G
    data[center + 2] = 200;  // B

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    REQUIRE(output.channels() == 3);

    const uint8_t* out_data = output.data();
    uint32_t out_center = 2 * output.stride() + 2 * 3;

    // Each channel should be eroded independently
    REQUIRE(out_data[out_center + 0] == 100);
    REQUIRE(out_data[out_center + 1] == 150);
    REQUIRE(out_data[out_center + 2] == 200);
  }
}

TEST_CASE("Erosion filter output dimensions", "[erosion]") {
  Erosion filter(5, Erosion::Shape::Rect);

  auto img_result = Image::Create(20, 15, 1);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE(result.has_value());

  const auto& output = result.value();
  REQUIRE(output.width() == 20);
  REQUIRE(output.height() == 15);
  REQUIRE(output.channels() == 1);
}

TEST_CASE("Erosion filter on uniform image", "[erosion]") {
  Erosion filter(3, Erosion::Shape::Rect);

  SECTION("All white image remains white (except borders)") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 255);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Interior should remain white
    REQUIRE(out_data[5 * output.stride() + 5] == 255);
  }

  SECTION("All black image remains black") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // All pixels should remain black
    for (uint32_t i = 0; i < 100; ++i) {
      REQUIRE(out_data[i] == 0);
    }
  }
}
