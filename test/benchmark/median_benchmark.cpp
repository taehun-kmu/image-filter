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

#include "imagefilter/filters/median.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("Median benchmark", "[benchmark][median]") {
  // Create a test image (1920x1080 RGB - Full HD)
  auto img_result = Image::Create(1920, 1080, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with some test data (simulating noisy image)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    // Add salt-and-pepper noise pattern
    data[i] = (i % 10 == 0) ? static_cast<uint8_t>(i % 256) : 128;
  }

  BENCHMARK("Median 3x3") {
    Median filter(3);
    auto result = filter.apply(img);
    return result.has_value();
  };

  BENCHMARK("Median 5x5") {
    Median filter(5);
    auto result = filter.apply(img);
    return result.has_value();
  };

  BENCHMARK("Median 7x7") {
    Median filter(7);
    auto result = filter.apply(img);
    return result.has_value();
  };
}
