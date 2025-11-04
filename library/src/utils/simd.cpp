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

#include "imagefilter/utils/simd.hpp"

#include <algorithm>
#include <cstring>

#ifdef __SSE2__
#include <emmintrin.h>  // SSE2
#endif

#ifdef __SSE4_1__
#include <smmintrin.h>  // SSE4.1
#endif

namespace imagefilter::utils {

void simd_add_u8(const uint8_t* a, const uint8_t* b, uint8_t* result) noexcept {
#ifdef __SSE2__
  // Load 4 bytes into lower part of 128-bit register
  // For proper SSE usage, we load 16 bytes but only use first 4
  __m128i va = _mm_cvtsi32_si128(*reinterpret_cast<const int32_t*>(a));
  __m128i vb = _mm_cvtsi32_si128(*reinterpret_cast<const int32_t*>(b));

  // Saturating add
  __m128i vresult = _mm_adds_epu8(va, vb);

  // Store result (first 4 bytes)
  *reinterpret_cast<int32_t*>(result) = _mm_cvtsi128_si32(vresult);
#else
  // Scalar fallback
  for (int i = 0; i < 4; ++i) {
    int sum = static_cast<int>(a[i]) + static_cast<int>(b[i]);
    result[i] = static_cast<uint8_t>(std::min(sum, 255));
  }
#endif
}

void simd_mul_f32(const float* a, const float* b, float* result) noexcept {
#ifdef __SSE2__
  // Load 4 floats (128 bits)
  __m128 va = _mm_loadu_ps(a);
  __m128 vb = _mm_loadu_ps(b);

  // Multiply
  __m128 vresult = _mm_mul_ps(va, vb);

  // Store result
  _mm_storeu_ps(result, vresult);
#else
  // Scalar fallback
  for (int i = 0; i < 4; ++i) {
    result[i] = a[i] * b[i];
  }
#endif
}

void simd_clamp_u8(const uint8_t* input, uint8_t min, uint8_t max,
                   uint8_t* result) noexcept {
#ifdef __SSE2__
  // Load 4 bytes
  __m128i vinput = _mm_cvtsi32_si128(*reinterpret_cast<const int32_t*>(input));

  // Create min/max vectors
  __m128i vmin = _mm_set1_epi8(static_cast<char>(min));
  __m128i vmax = _mm_set1_epi8(static_cast<char>(max));

  // Clamp: max(min, min(input, max))
  __m128i clamped = _mm_min_epu8(vinput, vmax);
  clamped = _mm_max_epu8(clamped, vmin);

  // Store result
  *reinterpret_cast<int32_t*>(result) = _mm_cvtsi128_si32(clamped);
#else
  // Scalar fallback
  for (int i = 0; i < 4; ++i) {
    result[i] = std::min(max, std::max(min, input[i]));
  }
#endif
}

void simd_convolve_row(const uint8_t* input, uint8_t* output,
                       uint32_t width, uint32_t channels,
                       const float* kernel, int kernel_size) noexcept {
  const int radius = kernel_size / 2;

  // Process each pixel
  for (uint32_t x = 0; x < width; ++x) {
    for (uint32_t c = 0; c < channels; ++c) {

#ifdef __SSE2__
      // Use SSE for accumulation
      __m128 acc = _mm_setzero_ps();

      // Process kernel in chunks of 4
      int k = 0;
      for (; k <= kernel_size - 4; k += 4) {
        int kx_base = k - radius;

        // Load 4 kernel values
        __m128 vkernel = _mm_loadu_ps(&kernel[k]);

        // Load 4 pixel values
        float pixels[4];
        for (int i = 0; i < 4; ++i) {
          int kx = kx_base + i;
          int sample_x = static_cast<int>(x) + kx;
          sample_x = std::max(0, std::min(sample_x, static_cast<int>(width) - 1));
          uint32_t offset = sample_x * channels + c;
          pixels[i] = static_cast<float>(input[offset]);
        }

        __m128 vpixels = _mm_loadu_ps(pixels);

        // Multiply and accumulate
        __m128 prod = _mm_mul_ps(vpixels, vkernel);
        acc = _mm_add_ps(acc, prod);
      }

      // Horizontal sum of accumulator
      float sum_array[4];
      _mm_storeu_ps(sum_array, acc);
      float sum = sum_array[0] + sum_array[1] + sum_array[2] + sum_array[3];

      // Process remaining kernel elements
      for (; k < kernel_size; ++k) {
        int kx = k - radius;
        int sample_x = static_cast<int>(x) + kx;
        sample_x = std::max(0, std::min(sample_x, static_cast<int>(width) - 1));

        uint32_t offset = sample_x * channels + c;
        sum += static_cast<float>(input[offset]) * kernel[k];
      }

#else
      // Scalar fallback
      float sum = 0.0f;

      for (int k = 0; k < kernel_size; ++k) {
        int kx = k - radius;
        int sample_x = static_cast<int>(x) + kx;
        sample_x = std::max(0, std::min(sample_x, static_cast<int>(width) - 1));

        uint32_t offset = sample_x * channels + c;
        sum += static_cast<float>(input[offset]) * kernel[k];
      }
#endif

      // Clamp and write output
      int result_val = static_cast<int>(sum + 0.5f);  // Round
      result_val = std::max(0, std::min(result_val, 255));

      uint32_t out_offset = x * channels + c;
      output[out_offset] = static_cast<uint8_t>(result_val);
    }
  }
}

}  // namespace imagefilter::utils
