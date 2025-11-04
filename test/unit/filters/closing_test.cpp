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

#include "imagefilter/filters/closing.hpp"
#include "imagefilter/filters/erosion.hpp"
#include "imagefilter/filters/dilation.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("Closing filter construction", "[closing]") {
  SECTION("Default constructor") {
    REQUIRE_NOTHROW(Closing());
  }

  SECTION("Constructor with custom kernel size") {
    REQUIRE_NOTHROW(Closing(5));
  }

  SECTION("Constructor with shape") {
    REQUIRE_NOTHROW(Closing(3, Closing::Shape::Rect));
    REQUIRE_NOTHROW(Closing(3, Closing::Shape::Circle));
    REQUIRE_NOTHROW(Closing(3, Closing::Shape::Cross));
  }
}

TEST_CASE("Closing filter validates input", "[closing]") {
  Closing filter;

  SECTION("Rejects empty image") {
    Image empty;
    auto result = filter.apply(empty);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Closing filter fills small gaps", "[closing]") {
  Closing filter(3, Closing::Shape::Rect);

  SECTION("Fills small gaps in objects") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 255);

    // Create small black gaps (holes)
    data[2 * img.stride() + 2] = 0;
    data[7 * img.stride() + 7] = 0;

    // Create larger black region that should survive
    for (uint32_t y = 4; y < 7; ++y) {
      for (uint32_t x = 4; x < 7; ++x) {
        data[y * img.stride() + x] = 0;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Small gaps should be filled
    REQUIRE(out_data[2 * output.stride() + 2] == 255);
    REQUIRE(out_data[7 * output.stride() + 7] == 255);

    // Larger region should remain (though possibly smaller)
    bool has_black = false;
    for (uint32_t y = 4; y < 7; ++y) {
      for (uint32_t x = 4; x < 7; ++x) {
        if (out_data[y * output.stride() + x] == 0) {
          has_black = true;
          break;
        }
      }
      if (has_black) break;
    }
    REQUIRE(has_black);
  }
}

TEST_CASE("Closing connects nearby objects", "[closing]") {
  Closing filter(3, Closing::Shape::Rect);

  SECTION("Connects nearby white regions") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    // Create two close white regions with small gap
    for (uint32_t y = 4; y < 6; ++y) {
      for (uint32_t x = 3; x < 5; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }
    for (uint32_t y = 4; y < 6; ++y) {
      for (uint32_t x = 6; x < 8; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Gap should be bridged
    REQUIRE(out_data[5 * output.stride() + 5] == 255);
  }
}

TEST_CASE("Closing preserves shape", "[closing]") {
  Closing filter(3, Closing::Shape::Rect);

  SECTION("Large region remains approximately same shape") {
    auto img_result = Image::Create(20, 20, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 400, 255);

    // Create large black square (6,6) to (14,14)
    for (uint32_t y = 6; y < 14; ++y) {
      for (uint32_t x = 6; x < 14; ++x) {
        data[y * img.stride() + x] = 0;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Center should still be black
    REQUIRE(out_data[10 * output.stride() + 10] == 0);

    // Shape should be preserved (though slightly smaller)
    bool has_structure = false;
    int black_count = 0;
    for (uint32_t y = 7; y < 13; ++y) {
      for (uint32_t x = 7; x < 13; ++x) {
        if (out_data[y * output.stride() + x] == 0) {
          black_count++;
        }
      }
    }
    // Should have substantial black region
    REQUIRE(black_count > 16);
  }
}

TEST_CASE("Closing matches manual dilation then erosion", "[closing]") {
  Closing filter(3, Closing::Shape::Rect);

  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  auto img = std::move(img_result.value());

  uint8_t* data = img.data();
  std::fill(data, data + 100, 255);

  // Create pattern
  for (uint32_t y = 3; y < 7; ++y) {
    for (uint32_t x = 3; x < 7; ++x) {
      data[y * img.stride() + x] = 0;
    }
  }

  // Apply closing
  auto closing_result = filter.apply(img);
  REQUIRE(closing_result.has_value());

  // Apply dilation then erosion manually
  Dilation dilation(3, Dilation::Shape::Rect);
  auto dilated_result = dilation.apply(img);
  REQUIRE(dilated_result.has_value());

  Erosion erosion(3, Erosion::Shape::Rect);
  auto manual_result = erosion.apply(dilated_result.value());
  REQUIRE(manual_result.has_value());

  // Results should be identical
  const auto& closing_output = closing_result.value();
  const auto& manual_output = manual_result.value();

  REQUIRE(closing_output.width() == manual_output.width());
  REQUIRE(closing_output.height() == manual_output.height());
  REQUIRE(closing_output.channels() == manual_output.channels());

  const uint8_t* closing_data = closing_output.data();
  const uint8_t* manual_data = manual_output.data();

  for (uint32_t i = 0; i < 100; ++i) {
    REQUIRE(closing_data[i] == manual_data[i]);
  }
}

TEST_CASE("Closing filter on RGB image", "[closing]") {
  Closing filter(3, Closing::Shape::Rect);

  SECTION("Processes each channel independently") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 300, 255);

    // Create pattern in each channel
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        uint32_t offset = y * img.stride() + x * 3;
        data[offset + 0] = 0;  // R
        data[offset + 1] = 0;  // G
        data[offset + 2] = 0;  // B
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    REQUIRE(output.channels() == 3);
  }
}

TEST_CASE("Closing filter output dimensions", "[closing]") {
  Closing filter(5, Closing::Shape::Rect);

  auto img_result = Image::Create(20, 15, 1);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE(result.has_value());

  const auto& output = result.value();
  REQUIRE(output.width() == 20);
  REQUIRE(output.height() == 15);
  REQUIRE(output.channels() == 1);
}

TEST_CASE("Closing filter with different shapes", "[closing]") {
  SECTION("Circle shape") {
    Closing filter(3, Closing::Shape::Circle);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 255);
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        data[y * img.stride() + x] = 0;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
  }

  SECTION("Cross shape") {
    Closing filter(3, Closing::Shape::Cross);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 255);
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        data[y * img.stride() + x] = 0;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
  }
}

TEST_CASE("Closing filter on uniform image", "[closing]") {
  Closing filter(3, Closing::Shape::Rect);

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

  SECTION("All black image remains mostly black") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Interior should remain black
    REQUIRE(out_data[5 * output.stride() + 5] == 0);
  }
}
