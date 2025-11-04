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
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "imagefilter/utils/simd.hpp"

using namespace imagefilter::utils;

TEST_CASE("SIMD availability", "[simd]") {
  SECTION("is_simd_available reports correctly") {
#ifdef __SSE2__
    REQUIRE(is_simd_available() == true);
    REQUIRE(simd_vector_width() == 16);
#else
    REQUIRE(is_simd_available() == false);
    REQUIRE(simd_vector_width() == 1);
#endif
  }
}

TEST_CASE("simd_add_u8 operations", "[simd]") {
  SECTION("Simple addition") {
    uint8_t a[4] = {10, 20, 30, 40};
    uint8_t b[4] = {5, 10, 15, 20};
    uint8_t result[4] = {0};

    simd_add_u8(a, b, result);

    REQUIRE(result[0] == 15);
    REQUIRE(result[1] == 30);
    REQUIRE(result[2] == 45);
    REQUIRE(result[3] == 60);
  }

  SECTION("Saturation at 255") {
    uint8_t a[4] = {200, 250, 255, 128};
    uint8_t b[4] = {100, 50, 1, 64};
    uint8_t result[4] = {0};

    simd_add_u8(a, b, result);

    REQUIRE(result[0] == 255);  // Saturated
    REQUIRE(result[1] == 255);  // Saturated
    REQUIRE(result[2] == 255);  // Saturated
    REQUIRE(result[3] == 192);  // Not saturated
  }

  SECTION("Zero addition") {
    uint8_t a[4] = {0, 0, 0, 0};
    uint8_t b[4] = {0, 0, 0, 0};
    uint8_t result[4] = {0};

    simd_add_u8(a, b, result);

    REQUIRE(result[0] == 0);
    REQUIRE(result[1] == 0);
    REQUIRE(result[2] == 0);
    REQUIRE(result[3] == 0);
  }
}

TEST_CASE("simd_mul_f32 operations", "[simd]") {
  SECTION("Simple multiplication") {
    float a[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    float b[4] = {2.0f, 3.0f, 4.0f, 5.0f};
    float result[4] = {0.0f};

    simd_mul_f32(a, b, result);

    REQUIRE_THAT(result[0], Catch::Matchers::WithinRel(2.0f, 0.0001f));
    REQUIRE_THAT(result[1], Catch::Matchers::WithinRel(6.0f, 0.0001f));
    REQUIRE_THAT(result[2], Catch::Matchers::WithinRel(12.0f, 0.0001f));
    REQUIRE_THAT(result[3], Catch::Matchers::WithinRel(20.0f, 0.0001f));
  }

  SECTION("Zero multiplication") {
    float a[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    float b[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float result[4] = {0.0f};

    simd_mul_f32(a, b, result);

    REQUIRE_THAT(result[0], Catch::Matchers::WithinRel(0.0f, 0.0001f));
    REQUIRE_THAT(result[1], Catch::Matchers::WithinRel(0.0f, 0.0001f));
    REQUIRE_THAT(result[2], Catch::Matchers::WithinRel(0.0f, 0.0001f));
    REQUIRE_THAT(result[3], Catch::Matchers::WithinRel(0.0f, 0.0001f));
  }

  SECTION("Negative values") {
    float a[4] = {-1.0f, 2.0f, -3.0f, 4.0f};
    float b[4] = {2.0f, -3.0f, 4.0f, -5.0f};
    float result[4] = {0.0f};

    simd_mul_f32(a, b, result);

    REQUIRE_THAT(result[0], Catch::Matchers::WithinRel(-2.0f, 0.0001f));
    REQUIRE_THAT(result[1], Catch::Matchers::WithinRel(-6.0f, 0.0001f));
    REQUIRE_THAT(result[2], Catch::Matchers::WithinRel(-12.0f, 0.0001f));
    REQUIRE_THAT(result[3], Catch::Matchers::WithinRel(-20.0f, 0.0001f));
  }
}

TEST_CASE("simd_clamp_u8 operations", "[simd]") {
  SECTION("Values within range") {
    uint8_t input[4] = {50, 100, 150, 200};
    uint8_t result[4] = {0};

    simd_clamp_u8(input, 0, 255, result);

    REQUIRE(result[0] == 50);
    REQUIRE(result[1] == 100);
    REQUIRE(result[2] == 150);
    REQUIRE(result[3] == 200);
  }

  SECTION("Clamp to lower bound") {
    uint8_t input[4] = {10, 20, 30, 40};
    uint8_t result[4] = {0};

    simd_clamp_u8(input, 50, 255, result);

    REQUIRE(result[0] == 50);
    REQUIRE(result[1] == 50);
    REQUIRE(result[2] == 50);
    REQUIRE(result[3] == 50);
  }

  SECTION("Clamp to upper bound") {
    uint8_t input[4] = {100, 150, 200, 250};
    uint8_t result[4] = {0};

    simd_clamp_u8(input, 0, 180, result);

    REQUIRE(result[0] == 100);
    REQUIRE(result[1] == 150);
    REQUIRE(result[2] == 180);
    REQUIRE(result[3] == 180);
  }

  SECTION("Narrow range") {
    uint8_t input[4] = {10, 128, 200, 255};
    uint8_t result[4] = {0};

    simd_clamp_u8(input, 100, 150, result);

    REQUIRE(result[0] == 100);
    REQUIRE(result[1] == 128);
    REQUIRE(result[2] == 150);
    REQUIRE(result[3] == 150);
  }
}

TEST_CASE("simd_convolve_row operations", "[simd]") {
  SECTION("Simple 3x1 kernel on grayscale") {
    uint8_t input[5] = {0, 100, 200, 100, 0};
    uint8_t output[5] = {0};
    float kernel[3] = {0.25f, 0.5f, 0.25f};

    simd_convolve_row(input, output, 5, 1, kernel, 3);

    // Boundary uses replicate padding
    // x=0: 0*0.25 + 0*0.5 + 100*0.25 = 25
    REQUIRE(output[0] == 25);

    // x=1: 0*0.25 + 100*0.5 + 200*0.25 = 100
    REQUIRE(output[1] == 100);

    // x=2: 100*0.25 + 200*0.5 + 100*0.25 = 150
    REQUIRE(output[2] == 150);

    // x=3: 200*0.25 + 100*0.5 + 0*0.25 = 100
    REQUIRE(output[3] == 100);

    // x=4: 100*0.25 + 0*0.5 + 0*0.25 = 25
    REQUIRE(output[4] == 25);
  }

  SECTION("Box blur 5x1 kernel") {
    uint8_t input[7] = {0, 0, 100, 100, 100, 0, 0};
    uint8_t output[7] = {0};
    float kernel[5] = {0.2f, 0.2f, 0.2f, 0.2f, 0.2f};

    simd_convolve_row(input, output, 7, 1, kernel, 5);

    // x=2 (center): (0 + 0 + 100 + 100 + 100) / 5 = 60
    REQUIRE(output[2] == 60);
  }

  SECTION("RGB image (3 channels)") {
    // 3 pixels, RGB
    uint8_t input[9] = {
      255, 0, 0,    // Red
      0, 255, 0,    // Green
      0, 0, 255     // Blue
    };
    uint8_t output[9] = {0};
    float kernel[3] = {0.25f, 0.5f, 0.25f};

    simd_convolve_row(input, output, 3, 3, kernel, 3);

    // Middle pixel should be average of neighbors
    // R channel: 255*0.25 + 0*0.5 + 0*0.25 = 64
    REQUIRE(output[3] == 64);
    // G channel: 0*0.25 + 255*0.5 + 0*0.25 = 128
    REQUIRE(output[4] == 128);
    // B channel: 0*0.25 + 0*0.5 + 255*0.25 = 64
    REQUIRE(output[5] == 64);
  }
}

TEST_CASE("Alignment helpers", "[simd]") {
  SECTION("is_aligned checks") {
    alignas(16) uint8_t buffer[32];

    REQUIRE(is_aligned(&buffer[0], 16));
    REQUIRE(is_aligned(&buffer[16], 16));
    REQUIRE_FALSE(is_aligned(&buffer[1], 16));
    REQUIRE(is_aligned(&buffer[1], 1));
    REQUIRE_FALSE(is_aligned(&buffer[3], 4));
    REQUIRE(is_aligned(&buffer[4], 4));
  }

  SECTION("align_ptr rounds up") {
    uint8_t buffer[32];
    uintptr_t base = reinterpret_cast<uintptr_t>(buffer);

    // If already aligned, no change
    if (base % 16 == 0) {
      REQUIRE(align_ptr(buffer, 16) == buffer);
    } else {
      // Should round up
      uintptr_t aligned = reinterpret_cast<uintptr_t>(align_ptr(buffer, 16));
      REQUIRE(aligned % 16 == 0);
      REQUIRE(aligned >= base);
      REQUIRE(aligned < base + 16);
    }
  }

  SECTION("align_ptr with different alignments") {
    uint8_t buffer[64];
    uint8_t* ptr = buffer + 1;  // Misaligned

    void* aligned_4 = align_ptr(ptr, 4);
    REQUIRE(is_aligned(aligned_4, 4));

    void* aligned_8 = align_ptr(ptr, 8);
    REQUIRE(is_aligned(aligned_8, 8));

    void* aligned_16 = align_ptr(ptr, 16);
    REQUIRE(is_aligned(aligned_16, 16));
  }
}

TEST_CASE("SIMD vs Scalar equivalence", "[simd][benchmark]") {
  SECTION("simd_add_u8 produces consistent results") {
    for (int trial = 0; trial < 100; ++trial) {
      uint8_t a[4] = {
        static_cast<uint8_t>(trial),
        static_cast<uint8_t>(trial + 50),
        static_cast<uint8_t>(trial + 100),
        static_cast<uint8_t>(trial + 150)
      };
      uint8_t b[4] = {10, 20, 30, 40};
      uint8_t result[4] = {0};

      simd_add_u8(a, b, result);

      // Verify saturation logic
      for (int i = 0; i < 4; ++i) {
        int expected = std::min(static_cast<int>(a[i]) + static_cast<int>(b[i]), 255);
        REQUIRE(result[i] == expected);
      }
    }
  }
}
