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

#ifndef IMAGEFILTER__FILTERS__SEPIA_HPP_
#define IMAGEFILTER__FILTERS__SEPIA_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Sepia tone filter using color matrix transformation.
 *
 * Applies a sepia tone effect to images using a standard color matrix
 * transformation. The sepia matrix converts RGB values to warm, brownish
 * tones reminiscent of old photographs.
 *
 * Transformation matrix:
 *   R' = 0.393*R + 0.769*G + 0.189*B
 *   G' = 0.349*R + 0.686*G + 0.168*B
 *   B' = 0.272*R + 0.534*G + 0.131*B
 *
 * Output values are clamped to [0, 255] range.
 *
 * Example usage:
 * @code
 * Sepia sepia;
 * Result<Image> result = sepia.apply(rgb_image);
 * @endcode
 */
class Sepia : public core::IFilter {
 public:
  /**
   * @brief Construct a Sepia filter.
   */
  Sepia() noexcept = default;

  /**
   * @brief Apply sepia tone effect to the input image.
   *
   * For RGB images (3 channels):
   * - Applies sepia color matrix transformation
   * - Returns 3-channel RGB image with sepia tone
   *
   * For grayscale images (1 channel):
   * - Converts to RGB first (replicating gray value)
   * - Applies sepia transformation
   * - Returns 3-channel RGB image
   *
   * @param input Input image (must be non-empty, 1 or 3 channels).
   * @return Result<Image> containing sepia-toned RGB image or error.
   *
   * @note Returns error if input is empty.
   * @note Returns error if input has unsupported channel count (not 1 or 3).
   * @note Output is always 3-channel RGB.
   * @note Output has same dimensions as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Apply sepia transformation to RGB pixel.
   * @param r Red component [0, 255].
   * @param g Green component [0, 255].
   * @param b Blue component [0, 255].
   * @param out_r Output red component (clamped to [0, 255]).
   * @param out_g Output green component (clamped to [0, 255]).
   * @param out_b Output blue component (clamped to [0, 255]).
   */
  static void apply_sepia(uint8_t r, uint8_t g, uint8_t b,
                          uint8_t& out_r, uint8_t& out_g, uint8_t& out_b) noexcept;

  /**
   * @brief Clamp value to [0, 255] range.
   * @param value Input value.
   * @return Clamped value as uint8_t.
   */
  static uint8_t clamp(int value) noexcept;
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__SEPIA_HPP_
