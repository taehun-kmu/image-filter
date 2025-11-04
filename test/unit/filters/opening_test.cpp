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

#include "imagefilter/filters/opening.hpp"
#include "imagefilter/filters/erosion.hpp"
#include "imagefilter/filters/dilation.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("Opening filter construction", "[opening]") {
  SECTION("Default constructor") {
    REQUIRE_NOTHROW(Opening());
  }

  SECTION("Constructor with custom kernel size") {
    REQUIRE_NOTHROW(Opening(5));
  }

  SECTION("Constructor with shape") {
    REQUIRE_NOTHROW(Opening(3, Opening::Shape::Rect));
    REQUIRE_NOTHROW(Opening(3, Opening::Shape::Circle));
    REQUIRE_NOTHROW(Opening(3, Opening::Shape::Cross));
  }
}

TEST_CASE("Opening filter validates input", "[opening]") {
  Opening filter;

  SECTION("Rejects empty image") {
    Image empty;
    auto result = filter.apply(empty);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Opening filter removes small objects", "[opening]") {
  Opening filter(3, Opening::Shape::Rect);

  SECTION("Removes small noise pixels") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    // Add small white noise (single pixels)
    data[2 * img.stride() + 2] = 255;
    data[7 * img.stride() + 7] = 255;

    // Add larger white square that should survive
    for (uint32_t y = 4; y < 7; ++y) {
      for (uint32_t x = 4; x < 7; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Small noise should be removed
    REQUIRE(out_data[2 * output.stride() + 2] == 0);
    REQUIRE(out_data[7 * output.stride() + 7] == 0);

    // Larger square should remain (though possibly smaller)
    bool has_white = false;
    for (uint32_t y = 4; y < 7; ++y) {
      for (uint32_t x = 4; x < 7; ++x) {
        if (out_data[y * output.stride() + x] == 255) {
          has_white = true;
          break;
        }
      }
      if (has_white) break;
    }
    REQUIRE(has_white);
  }
}

TEST_CASE("Opening preserves shape", "[opening]") {
  Opening filter(3, Opening::Shape::Rect);

  SECTION("Large square remains approximately same shape") {
    auto img_result = Image::Create(20, 20, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 400, 0);

    // Create large white square (6,6) to (14,14)
    for (uint32_t y = 6; y < 14; ++y) {
      for (uint32_t x = 6; x < 14; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    const uint8_t* out_data = output.data();

    // Center should still be white
    REQUIRE(out_data[10 * output.stride() + 10] == 255);

    // Shape should be preserved (though slightly smaller)
    bool has_structure = false;
    int white_count = 0;
    for (uint32_t y = 7; y < 13; ++y) {
      for (uint32_t x = 7; x < 13; ++x) {
        if (out_data[y * output.stride() + x] == 255) {
          white_count++;
        }
      }
    }
    // Should have substantial white region
    REQUIRE(white_count > 16);
  }
}

TEST_CASE("Opening matches manual erosion then dilation", "[opening]") {
  Opening filter(3, Opening::Shape::Rect);

  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  auto img = std::move(img_result.value());

  uint8_t* data = img.data();
  std::fill(data, data + 100, 0);

  // Create pattern
  for (uint32_t y = 3; y < 7; ++y) {
    for (uint32_t x = 3; x < 7; ++x) {
      data[y * img.stride() + x] = 255;
    }
  }

  // Apply opening
  auto opening_result = filter.apply(img);
  REQUIRE(opening_result.has_value());

  // Apply erosion then dilation manually
  Erosion erosion(3, Erosion::Shape::Rect);
  auto eroded_result = erosion.apply(img);
  REQUIRE(eroded_result.has_value());

  Dilation dilation(3, Dilation::Shape::Rect);
  auto manual_result = dilation.apply(eroded_result.value());
  REQUIRE(manual_result.has_value());

  // Results should be identical
  const auto& opening_output = opening_result.value();
  const auto& manual_output = manual_result.value();

  REQUIRE(opening_output.width() == manual_output.width());
  REQUIRE(opening_output.height() == manual_output.height());
  REQUIRE(opening_output.channels() == manual_output.channels());

  const uint8_t* opening_data = opening_output.data();
  const uint8_t* manual_data = manual_output.data();

  for (uint32_t i = 0; i < 100; ++i) {
    REQUIRE(opening_data[i] == manual_data[i]);
  }
}

TEST_CASE("Opening filter on RGB image", "[opening]") {
  Opening filter(3, Opening::Shape::Rect);

  SECTION("Processes each channel independently") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 300, 0);

    // Create pattern in each channel
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        uint32_t offset = y * img.stride() + x * 3;
        data[offset + 0] = 255;  // R
        data[offset + 1] = 255;  // G
        data[offset + 2] = 255;  // B
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    REQUIRE(output.channels() == 3);
  }
}

TEST_CASE("Opening filter output dimensions", "[opening]") {
  Opening filter(5, Opening::Shape::Rect);

  auto img_result = Image::Create(20, 15, 1);
  REQUIRE(img_result.has_value());

  auto result = filter.apply(img_result.value());
  REQUIRE(result.has_value());

  const auto& output = result.value();
  REQUIRE(output.width() == 20);
  REQUIRE(output.height() == 15);
  REQUIRE(output.channels() == 1);
}

TEST_CASE("Opening filter with different shapes", "[opening]") {
  SECTION("Circle shape") {
    Opening filter(3, Opening::Shape::Circle);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
  }

  SECTION("Cross shape") {
    Opening filter(3, Opening::Shape::Cross);
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        data[y * img.stride() + x] = 255;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());
  }
}

TEST_CASE("Opening filter on uniform image", "[opening]") {
  Opening filter(3, Opening::Shape::Rect);

  SECTION("All white image remains mostly white") {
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
