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

#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

TEST_CASE("GaussianBlur benchmark", "[benchmark][gaussian_blur]") {
  // Create a test image (1920x1080 RGB - Full HD)
  auto img_result = Image::Create(1920, 1080, 3);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with some test data
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = static_cast<uint8_t>(i % 256);
  }

  BENCHMARK("GaussianBlur 5x5 sigma=1.0") {
    GaussianBlur blur(5, 1.0);
    auto result = blur.apply(img);
    return result.has_value();
  };

  BENCHMARK("GaussianBlur 7x7 sigma=1.5") {
    GaussianBlur blur(7, 1.5);
    auto result = blur.apply(img);
    return result.has_value();
  };

  BENCHMARK("GaussianBlur 9x9 sigma=2.0") {
    GaussianBlur blur(9, 2.0);
    auto result = blur.apply(img);
    return result.has_value();
  };
}
