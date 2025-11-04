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
#include <catch2/benchmark/catch_benchmark.hpp>

#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/core/image.hpp"

using namespace imagefilter;

TEST_CASE("BoxBlur SIMD Performance", "[box_blur][simd][benchmark][!benchmark]") {
  SECTION("640x480 RGB image") {
    auto image_result = core::Image::Create(640, 480, 3);
    REQUIRE(image_result.has_value());
    core::Image image = std::move(image_result.value());

    // Fill with test pattern
    uint8_t* data = image.data();
    for (uint32_t i = 0; i < image.width() * image.height() * image.channels(); ++i) {
      data[i] = static_cast<uint8_t>(i % 256);
    }

    filters::BoxBlur blur_3x3(3);
    filters::BoxBlur blur_5x5(5);
    filters::BoxBlur blur_7x7(7);

    BENCHMARK("BoxBlur 3x3 (640x480 RGB)") {
      auto result = blur_3x3.apply(image);
      return result.has_value();
    };

    BENCHMARK("BoxBlur 5x5 (640x480 RGB)") {
      auto result = blur_5x5.apply(image);
      return result.has_value();
    };

    BENCHMARK("BoxBlur 7x7 (640x480 RGB)") {
      auto result = blur_7x7.apply(image);
      return result.has_value();
    };
  }

  SECTION("1280x720 RGB image") {
    auto image_result = core::Image::Create(1280, 720, 3);
    REQUIRE(image_result.has_value());
    core::Image image = std::move(image_result.value());

    // Fill with test pattern
    uint8_t* data = image.data();
    for (uint32_t i = 0; i < image.width() * image.height() * image.channels(); ++i) {
      data[i] = static_cast<uint8_t>(i % 256);
    }

    filters::BoxBlur blur_5x5(5);

    BENCHMARK("BoxBlur 5x5 (1280x720 RGB)") {
      auto result = blur_5x5.apply(image);
      return result.has_value();
    };
  }

  SECTION("1920x1080 RGB image") {
    auto image_result = core::Image::Create(1920, 1080, 3);
    REQUIRE(image_result.has_value());
    core::Image image = std::move(image_result.value());

    // Fill with test pattern
    uint8_t* data = image.data();
    for (uint32_t i = 0; i < image.width() * image.height() * image.channels(); ++i) {
      data[i] = static_cast<uint8_t>(i % 256);
    }

    filters::BoxBlur blur_5x5(5);

    BENCHMARK("BoxBlur 5x5 (1920x1080 RGB)") {
      auto result = blur_5x5.apply(image);
      return result.has_value();
    };
  }
}
