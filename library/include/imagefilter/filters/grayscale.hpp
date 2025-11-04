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

#ifndef IMAGEFILTER__FILTERS__GRAYSCALE_HPP_
#define IMAGEFILTER__FILTERS__GRAYSCALE_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Grayscale conversion filter using weighted luminance.
 *
 * Converts color images to grayscale using the ITU-R BT.601 standard
 * luminance formula:
 *   Y = 0.299 * R + 0.587 * G + 0.114 * B
 *
 * These weights reflect the human eye's different sensitivity to
 * red, green, and blue light.
 *
 * Already-grayscale images are returned as a copy without modification.
 *
 * Example usage:
 * @code
 * Grayscale gray;
 * Result<Image> result = gray.apply(rgb_image);
 * @endcode
 */
class Grayscale : public core::IFilter {
 public:
  /**
   * @brief Construct a Grayscale filter.
   */
  Grayscale() noexcept = default;

  /**
   * @brief Convert input image to grayscale.
   *
   * For RGB images (3 channels):
   * - Applies weighted sum: Y = 0.299*R + 0.587*G + 0.114*B
   * - Returns single-channel grayscale image
   *
   * For grayscale images (1 channel):
   * - Returns a copy of the input unchanged
   *
   * @param input Input image (must be non-empty, 1 or 3 channels).
   * @return Result<Image> containing grayscale image or error.
   *
   * @note Returns error if input is empty.
   * @note Returns error if input has unsupported channel count (not 1 or 3).
   * @note Output is always 1-channel grayscale.
   * @note Output has same dimensions as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Convert RGB pixel to grayscale using ITU-R BT.601 weights.
   * @param r Red component [0, 255].
   * @param g Green component [0, 255].
   * @param b Blue component [0, 255].
   * @return Grayscale value [0, 255].
   */
  static uint8_t to_grayscale(uint8_t r, uint8_t g, uint8_t b) noexcept;
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__GRAYSCALE_HPP_
