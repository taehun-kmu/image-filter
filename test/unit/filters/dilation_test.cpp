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

#include "imagefilter/filters/dilation.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("Dilation filter construction", "[dilation]") {
  SECTION("Default constructor") {
    REQUIRE_NOTHROW(Dilation());
  }

  SECTION("Constructor with custom kernel size") {
    REQUIRE_NOTHROW(Dilation(5));
  }

  SECTION("Constructor with shape") {
    REQUIRE_NOTHROW(Dilation(3, Dilation::Shape::Rect));
    REQUIRE_NOTHROW(Dilation(3, Dilation::Shape::Circle));
    REQUIRE_NOTHROW(Dilation(3, Dilation::Shape::Cross));
  }
}

TEST_CASE("Dilation filter validates input", "[dilation]") {
  Dilation filter;

  SECTION("Rejects empty image") {
    Image empty;
    auto result = filter.apply(empty);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("Rejects even kernel size") {
    Dilation invalid(4);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());

    auto result = invalid.apply(img_result.value());
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("Rejects kernel size < 3") {
    Dilation invalid(1);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());

    auto result = invalid.apply(img_result.value());
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Dilation filter on binary image", "[dilation]") {
  SECTION("Expands white square on black background") {
    Dilation filter(3, Dilation::Shape::Rect);

    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    // Create white square (4,4) to (6,6) - small 3x3 square
    for (uint32_t y = 4; y < 7; ++y) {
      for (uint32_t x = 4; x < 7; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Square should be dilated (larger)
    // Center should still be white
    REQUIRE(out_data[5 * output.stride() + 5] == 255);

    // Neighbors should now be white (dilated)
    REQUIRE(out_data[3 * output.stride() + 5] == 255);  // Top neighbor
    REQUIRE(out_data[7 * output.stride() + 5] == 255);  // Bottom neighbor
  }

  SECTION("Fills small gaps") {
    Dilation filter(3, Dilation::Shape::Rect);

    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    // Create two close white pixels with gap
    data[5 * img.stride() + 4] = 255;
    data[5 * img.stride() + 6] = 255;

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Gap should be filled
    REQUIRE(out_data[5 * output.stride() + 5] == 255);
  }
}

TEST_CASE("Dilation filter shape tests", "[dilation]") {
  SECTION("Rectangular shape") {
    Dilation filter(3, Dilation::Shape::Rect);

    auto img_result = Image::Create(7, 7, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 49, 0);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 7);
    REQUIRE(result.value().height() == 7);
  }

  SECTION("Circular shape") {
    Dilation filter(3, Dilation::Shape::Circle);

    auto img_result = Image::Create(7, 7, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 49, 0);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 7);
    REQUIRE(result.value().height() == 7);
  }

  SECTION("Cross shape") {
    Dilation filter(3, Dilation::Shape::Cross);

    auto img_result = Image::Create(7, 7, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 49, 0);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 7);
    REQUIRE(result.value().height() == 7);
  }
}

TEST_CASE("Dilation filter on grayscale image", "[dilation]") {
  Dilation filter(3, Dilation::Shape::Rect);

  SECTION("Computes maximum in neighborhood") {
    auto img_result = Image::Create(5, 5, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    for (uint32_t i = 0; i < 25; ++i) {
      data[i] = 50;
    }

    // Set center pixel to higher value
    data[2 * img.stride() + 2] = 200;

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Neighbors of center should be dilated to maximum value
    REQUIRE(out_data[2 * output.stride() + 2] == 200);
    REQUIRE(out_data[2 * output.stride() + 1] == 200);  // Left neighbor
    REQUIRE(out_data[2 * output.stride() + 3] == 200);  // Right neighbor
  }
}

TEST_CASE("Dilation filter on RGB image", "[dilation]") {
  Dilation filter(3, Dilation::Shape::Rect);

  SECTION("Processes each channel independently") {
    auto img_result = Image::Create(5, 5, 3);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 75, 0);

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

    // Each channel should be dilated independently
    REQUIRE(out_data[out_center + 0] == 100);
    REQUIRE(out_data[out_center + 1] == 150);
    REQUIRE(out_data[out_center + 2] == 200);
  }
}

TEST_CASE("Dilation filter output dimensions", "[dilation]") {
  Dilation filter(5, Dilation::Shape::Rect);

  auto img_result = Image::Create(20, 15, 1);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE(result.has_value());

  const auto& output = result.value();
  REQUIRE(output.width() == 20);
  REQUIRE(output.height() == 15);
  REQUIRE(output.channels() == 1);
}

TEST_CASE("Dilation filter on uniform image", "[dilation]") {
  Dilation filter(3, Dilation::Shape::Rect);

  SECTION("All white image remains white") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 255);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // All pixels should remain white
    for (uint32_t i = 0; i < 100; ++i) {
      REQUIRE(out_data[i] == 255);
    }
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
