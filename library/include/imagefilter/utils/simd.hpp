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

#ifndef IMAGEFILTER__UTILS__SIMD_HPP_
#define IMAGEFILTER__UTILS__SIMD_HPP_

#include <cstddef>
#include <cstdint>

namespace imagefilter::utils {

/**
 * @brief SIMD utilities for vectorized operations.
 *
 * Provides portable abstractions for 4-way parallel operations using
 * SSE intrinsics when available, with fallback to scalar implementations.
 *
 * All functions automatically use SIMD acceleration when compiled with
 * SSE support (__SSE2__ defined), otherwise fall back to scalar operations.
 *
 * Alignment requirements:
 * - For best performance, input/output pointers should be 16-byte aligned
 * - Unaligned operations are supported but may be slower
 */

/**
 * @brief Check if SIMD (SSE) is available at compile time.
 * @return True if SSE2 support is compiled in, false otherwise.
 */
constexpr bool is_simd_available() noexcept {
#ifdef __SSE2__
  return true;
#else
  return false;
#endif
}

/**
 * @brief Get SIMD vector width in bytes.
 * @return 16 for SSE (128-bit), 1 for scalar fallback.
 */
constexpr size_t simd_vector_width() noexcept {
#ifdef __SSE2__
  return 16;
#else
  return 1;
#endif
}

/**
 * @brief Add uint8_t values with saturation (4-way parallel).
 *
 * Performs saturating addition: result = min(a + b, 255).
 *
 * @param a First operand pointer (4 uint8_t values).
 * @param b Second operand pointer (4 uint8_t values).
 * @param result Output pointer (4 uint8_t values).
 *
 * @note For SSE: pointers should be 16-byte aligned for best performance.
 * @note Processes exactly 4 values regardless of SIMD availability.
 */
void simd_add_u8(const uint8_t* a, const uint8_t* b, uint8_t* result) noexcept;

/**
 * @brief Multiply float values (4-way parallel).
 *
 * @param a First operand pointer (4 float values).
 * @param b Second operand pointer (4 float values).
 * @param result Output pointer (4 float values).
 *
 * @note For SSE: pointers should be 16-byte aligned for best performance.
 */
void simd_mul_f32(const float* a, const float* b, float* result) noexcept;

/**
 * @brief Clamp uint8_t values to range [min, max] (4-way parallel).
 *
 * @param input Input pointer (4 uint8_t values).
 * @param min Minimum value.
 * @param max Maximum value.
 * @param result Output pointer (4 uint8_t values).
 */
void simd_clamp_u8(const uint8_t* input, uint8_t min, uint8_t max,
                   uint8_t* result) noexcept;

/**
 * @brief Vectorized horizontal convolution for a single row.
 *
 * Applies 1D convolution kernel to a row of pixels. Processes multiple
 * pixels in parallel using SIMD when available.
 *
 * @param input Input row data.
 * @param output Output row buffer.
 * @param width Row width in pixels.
 * @param channels Number of channels per pixel (1 or 3).
 * @param kernel Convolution kernel coefficients.
 * @param kernel_size Kernel size (must be odd).
 *
 * @note Uses replicate padding at boundaries.
 * @note Kernel coefficients should sum to 1.0 for normalized output.
 */
void simd_convolve_row(const uint8_t* input, uint8_t* output,
                       uint32_t width, uint32_t channels,
                       const float* kernel, int kernel_size) noexcept;

/**
 * @brief Check if a pointer is aligned to N bytes.
 *
 * @param ptr Pointer to check.
 * @param alignment Required alignment in bytes (must be power of 2).
 * @return True if aligned, false otherwise.
 */
inline bool is_aligned(const void* ptr, size_t alignment) noexcept {
  return (reinterpret_cast<uintptr_t>(ptr) & (alignment - 1)) == 0;
}

/**
 * @brief Align a pointer up to the next N-byte boundary.
 *
 * @param ptr Pointer to align.
 * @param alignment Alignment boundary in bytes (must be power of 2).
 * @return Aligned pointer.
 *
 * @note Only use for advancing pointers within a buffer.
 * @note Does not allocate memory.
 */
inline void* align_ptr(void* ptr, size_t alignment) noexcept {
  uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
  uintptr_t aligned = (addr + alignment - 1) & ~(alignment - 1);
  return reinterpret_cast<void*>(aligned);
}

/**
 * @brief Const version of align_ptr.
 */
inline const void* align_ptr(const void* ptr, size_t alignment) noexcept {
  uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
  uintptr_t aligned = (addr + alignment - 1) & ~(alignment - 1);
  return reinterpret_cast<const void*>(aligned);
}

}  // namespace imagefilter::utils

#endif  // IMAGEFILTER__UTILS__SIMD_HPP_
