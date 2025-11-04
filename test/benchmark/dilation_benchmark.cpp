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

#include "imagefilter/filters/dilation.hpp"
#include "imagefilter/core/image.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("Dilation filter performance", "[dilation][benchmark]") {
  // Create test image 256x256 grayscale
  auto img_result = Image::Create(256, 256, 1);
  REQUIRE(img_result.has_value());
  auto img = std::move(img_result.value());

  // Fill with pattern
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < 256; ++y) {
    for (uint32_t x = 0; x < 256; ++x) {
      data[y * img.stride() + x] = ((x + y) % 2 == 0) ? 255 : 0;
    }
  }

  Dilation filter(3, Dilation::Shape::Rect);

  BENCHMARK("Dilation 3x3 Rect 256x256") {
    return filter.apply(img);
  };
}
