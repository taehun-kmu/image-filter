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

#include "imagefilter/utils/simd.hpp"
#include <vector>

using namespace imagefilter::utils;

TEST_CASE("SIMD Performance Benchmarks", "[simd][benchmark][!benchmark]") {
  SECTION("simd_add_u8 throughput") {
    constexpr int iterations = 10000;
    std::vector<uint8_t> a(iterations * 4);
    std::vector<uint8_t> b(iterations * 4);
    std::vector<uint8_t> result(iterations * 4);

    // Initialize with test data
    for (int i = 0; i < iterations * 4; ++i) {
      a[i] = static_cast<uint8_t>(i % 256);
      b[i] = static_cast<uint8_t>((i + 100) % 256);
    }

    BENCHMARK("simd_add_u8 x10000") {
      for (int i = 0; i < iterations; ++i) {
        simd_add_u8(&a[i * 4], &b[i * 4], &result[i * 4]);
      }
      return result[0];
    };
  }

  SECTION("simd_mul_f32 throughput") {
    constexpr int iterations = 10000;
    std::vector<float> a(iterations * 4);
    std::vector<float> b(iterations * 4);
    std::vector<float> result(iterations * 4);

    // Initialize with test data
    for (int i = 0; i < iterations * 4; ++i) {
      a[i] = static_cast<float>(i) * 0.1f;
      b[i] = static_cast<float>(i) * 0.2f;
    }

    BENCHMARK("simd_mul_f32 x10000") {
      for (int i = 0; i < iterations; ++i) {
        simd_mul_f32(&a[i * 4], &b[i * 4], &result[i * 4]);
      }
      return result[0];
    };
  }

  SECTION("simd_convolve_row vs scalar") {
    constexpr uint32_t width = 1280;
    constexpr uint32_t channels = 3;
    std::vector<uint8_t> input(width * channels);
    std::vector<uint8_t> output(width * channels);
    std::vector<float> kernel = {0.0625f, 0.25f, 0.375f, 0.25f, 0.0625f};

    // Initialize with test pattern
    for (uint32_t i = 0; i < width * channels; ++i) {
      input[i] = static_cast<uint8_t>(i % 256);
    }

    BENCHMARK("simd_convolve_row 1280x1 RGB") {
      simd_convolve_row(input.data(), output.data(), width, channels,
                        kernel.data(), static_cast<int>(kernel.size()));
      return output[0];
    };
  }

  SECTION("Large kernel convolution") {
    constexpr uint32_t width = 640;
    constexpr uint32_t channels = 3;
    std::vector<uint8_t> input(width * channels);
    std::vector<uint8_t> output(width * channels);

    // 9-tap kernel
    std::vector<float> kernel(9, 1.0f / 9.0f);

    for (uint32_t i = 0; i < width * channels; ++i) {
      input[i] = static_cast<uint8_t>(i % 256);
    }

    BENCHMARK("simd_convolve_row 640x1 RGB (9-tap)") {
      simd_convolve_row(input.data(), output.data(), width, channels,
                        kernel.data(), static_cast<int>(kernel.size()));
      return output[0];
    };
  }
}
