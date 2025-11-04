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
#include <catch2/catch_approx.hpp>

#include "imagefilter/filters/canny.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;
using Catch::Approx;

TEST_CASE("Canny filter construction", "[canny]") {
  SECTION("Default constructor") {
    REQUIRE_NOTHROW(Canny());
  }

  SECTION("Constructor with custom thresholds") {
    REQUIRE_NOTHROW(Canny(30.0, 100.0));
  }
}

TEST_CASE("Canny filter validates input", "[canny]") {
  Canny filter;

  SECTION("Rejects empty image") {
    Image empty;
    auto result = filter.apply(empty);
    REQUIRE_FALSE(result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("Canny filter handles grayscale images", "[canny]") {
  Canny filter(50.0, 150.0);

  SECTION("Detects horizontal edge") {
    // Create image with horizontal edge in the middle
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    for (uint32_t y = 0; y < 10; ++y) {
      for (uint32_t x = 0; x < 10; ++x) {
        // Top half white, bottom half black
        data[y * img.stride() + x] = (y < 5) ? 255 : 0;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    REQUIRE(output.width() == 10);
    REQUIRE(output.height() == 10);
    REQUIRE(output.channels() == 1);

    // Check that edge is detected around the middle rows
    const uint8_t* out_data = output.data();
    bool edge_detected = false;
    for (uint32_t y = 3; y < 7; ++y) {
      for (uint32_t x = 2; x < 8; ++x) {
        if (out_data[y * output.stride() + x] == 255) {
          edge_detected = true;
          break;
        }
      }
      if (edge_detected) break;
    }
    REQUIRE(edge_detected);
  }

  SECTION("Detects vertical edge") {
    // Create image with vertical edge in the middle
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    for (uint32_t y = 0; y < 10; ++y) {
      for (uint32_t x = 0; x < 10; ++x) {
        // Left half white, right half black
        data[y * img.stride() + x] = (x < 5) ? 255 : 0;
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    REQUIRE(output.width() == 10);
    REQUIRE(output.height() == 10);
    REQUIRE(output.channels() == 1);

    // Check that edge is detected around the middle columns
    const uint8_t* out_data = output.data();
    bool edge_detected = false;
    for (uint32_t y = 2; y < 8; ++y) {
      for (uint32_t x = 3; x < 7; ++x) {
        if (out_data[y * output.stride() + x] == 255) {
          edge_detected = true;
          break;
        }
      }
      if (edge_detected) break;
    }
    REQUIRE(edge_detected);
  }
}

TEST_CASE("Canny filter handles RGB images", "[canny]") {
  Canny filter(50.0, 150.0);

  SECTION("Converts RGB to grayscale and detects edges") {
    // Create RGB image with horizontal edge
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    for (uint32_t y = 0; y < 10; ++y) {
      for (uint32_t x = 0; x < 10; ++x) {
        uint32_t offset = y * img.stride() + x * 3;
        // Top half white, bottom half black
        uint8_t value = (y < 5) ? 255 : 0;
        data[offset + 0] = value;  // R
        data[offset + 1] = value;  // G
        data[offset + 2] = value;  // B
      }
    }

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    const auto& output = result.value();
    REQUIRE(output.width() == 10);
    REQUIRE(output.height() == 10);
    REQUIRE(output.channels() == 1);

    // Edge should be detected
    const uint8_t* out_data = output.data();
    bool edge_detected = false;
    for (uint32_t i = 0; i < 100; ++i) {
      if (out_data[i] == 255) {
        edge_detected = true;
        break;
      }
    }
    REQUIRE(edge_detected);
  }
}

TEST_CASE("Canny filter threshold effects", "[canny]") {
  SECTION("Low threshold detects more edges") {
    // Create image with weak edge
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    for (uint32_t y = 0; y < 10; ++y) {
      for (uint32_t x = 0; x < 10; ++x) {
        // Weak gradient: 200 to 100
        data[y * img.stride() + x] = (y < 5) ? 200 : 100;
      }
    }

    // Low thresholds should detect the weak edge
    Canny low_filter(10.0, 30.0);
    auto low_result = low_filter.apply(img);
    REQUIRE(low_result.has_value());

    // High thresholds may not detect the weak edge
    Canny high_filter(100.0, 200.0);
    auto high_result = high_filter.apply(img);
    REQUIRE(high_result.has_value());

    // Count edges in both outputs
    const uint8_t* low_data = low_result.value().data();
    const uint8_t* high_data = high_result.value().data();

    int low_edge_count = 0;
    int high_edge_count = 0;
    for (uint32_t i = 0; i < 100; ++i) {
      if (low_data[i] == 255) low_edge_count++;
      if (high_data[i] == 255) high_edge_count++;
    }

    // Low threshold should detect at least as many edges
    REQUIRE(low_edge_count >= high_edge_count);
  }
}

TEST_CASE("Canny filter produces binary output", "[canny]") {
  Canny filter(50.0, 150.0);

  // Create simple test image
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  auto img = std::move(img_result.value());

  uint8_t* data = img.data();
  for (uint32_t y = 0; y < 10; ++y) {
    for (uint32_t x = 0; x < 10; ++x) {
      data[y * img.stride() + x] = (y < 5) ? 255 : 0;
    }
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());

  // Check that output only contains 0 or 255
  const uint8_t* out_data = result.value().data();
  for (uint32_t i = 0; i < 100; ++i) {
    REQUIRE((out_data[i] == 0 || out_data[i] == 255));
  }
}

TEST_CASE("Canny filter on uniform image", "[canny]") {
  Canny filter(50.0, 150.0);

  SECTION("All white image has no edges") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 255);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    // No edges should be detected
    const uint8_t* out_data = result.value().data();
    bool has_edge = false;
    for (uint32_t i = 0; i < 100; ++i) {
      if (out_data[i] == 255) {
        has_edge = true;
        break;
      }
    }
    REQUIRE_FALSE(has_edge);
  }

  SECTION("All black image has no edges") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    auto img = std::move(img_result.value());

    uint8_t* data = img.data();
    std::fill(data, data + 100, 0);

    auto result = filter.apply(img);
    REQUIRE(result.has_value());

    // No edges should be detected
    const uint8_t* out_data = result.value().data();
    bool has_edge = false;
    for (uint32_t i = 0; i < 100; ++i) {
      if (out_data[i] == 255) {
        has_edge = true;
        break;
      }
    }
    REQUIRE_FALSE(has_edge);
  }
}

TEST_CASE("Canny filter detects rectangle edges", "[canny]") {
  Canny filter(50.0, 150.0);

  // Create image with white rectangle on black background
  auto img_result = Image::Create(20, 20, 1);
  REQUIRE(img_result.has_value());
  auto img = std::move(img_result.value());

  uint8_t* data = img.data();
  std::fill(data, data + 400, 0);

  // Draw white rectangle (5,5) to (15,15)
  for (uint32_t y = 5; y < 15; ++y) {
    for (uint32_t x = 5; x < 15; ++x) {
      data[y * img.stride() + x] = 255;
    }
  }

  auto result = filter.apply(img);
  REQUIRE(result.has_value());

  const auto& output = result.value();
  REQUIRE(output.width() == 20);
  REQUIRE(output.height() == 20);
  REQUIRE(output.channels() == 1);

  // Edges should be detected around the rectangle boundaries
  const uint8_t* out_data = output.data();
  bool edge_detected = false;
  for (uint32_t y = 4; y < 16; ++y) {
    for (uint32_t x = 4; x < 16; ++x) {
      if (out_data[y * output.stride() + x] == 255) {
        edge_detected = true;
        break;
      }
    }
    if (edge_detected) break;
  }
  REQUIRE(edge_detected);
}
