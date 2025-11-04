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

#ifndef IMAGEFILTER__FILTERS__SHARPEN_HPP_
#define IMAGEFILTER__FILTERS__SHARPEN_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Sharpen filter using Laplacian kernel.
 *
 * Enhances edges and details in an image using a Laplacian-based
 * sharpening kernel. The filter applies a 3x3 convolution kernel:
 *   [ 0, -1,  0]
 *   [-1,  5, -1]
 *   [ 0, -1,  0]
 *
 * This kernel can be scaled by a strength parameter to control the
 * sharpening intensity. Results are clamped to [0, 255] range.
 *
 * Example usage:
 * @code
 * Sharpen sharpen(1.5);  // 1.5x strength
 * Result<Image> result = sharpen.apply(input_image);
 * @endcode
 */
class Sharpen : public core::IFilter {
 public:
  /**
   * @brief Construct a Sharpen filter with specified strength.
   *
   * @param strength Sharpening strength multiplier (default 1.0).
   *                 Values > 1.0 increase sharpening effect.
   *                 Values < 1.0 decrease sharpening effect.
   *                 Typical range: [0.5, 2.0]
   */
  explicit Sharpen(double strength = 1.0) noexcept;

  /**
   * @brief Apply sharpening to the input image.
   *
   * Applies Laplacian-based sharpening convolution to enhance edges.
   * The kernel is scaled by the strength parameter. Output values are
   * clamped to [0, 255] to prevent overflow/underflow.
   *
   * Edge pixels are handled using replicate padding.
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing sharpened image or error.
   *
   * @note Returns error if input image is empty.
   * @note Output image has same dimensions and channels as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Clamp value to [0, 255] range.
   * @param value Input value.
   * @return Clamped value as uint8_t.
   */
  static uint8_t clamp(int value) noexcept;

  const double strength_;  ///< Sharpening strength multiplier.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__SHARPEN_HPP_
