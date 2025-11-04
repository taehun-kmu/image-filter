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

#ifndef IMAGEFILTER__FILTERS__BOX_BLUR_HPP_
#define IMAGEFILTER__FILTERS__BOX_BLUR_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Box blur filter using separable convolution.
 *
 * Applies a box blur (average blur) to an image using a separable kernel
 * optimization. The blur is applied in two passes: horizontal then vertical,
 * reducing complexity from O(k²) to O(2k) per pixel.
 *
 * Edge pixels are handled using replicate padding (border pixels are repeated).
 *
 * Example usage:
 * @code
 * BoxBlur blur(5);  // 5x5 kernel
 * Result<Image> result = blur.apply(input_image);
 * @endcode
 */
class BoxBlur : public core::IFilter {
 public:
  /**
   * @brief Construct a BoxBlur filter with specified kernel size.
   *
   * @param kernel_size Size of the blur kernel (must be odd and >= 3).
   *                    Default is 3 for a 3x3 kernel.
   *
   * @note The kernel size must be odd. Even values will be rejected during
   *       construction validation.
   */
  explicit BoxBlur(int kernel_size = 3) noexcept;

  /**
   * @brief Apply box blur to the input image.
   *
   * Performs separable box blur convolution:
   * 1. Horizontal pass: blur each row
   * 2. Vertical pass: blur each column of the horizontal result
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing blurred image or error.
   *
   * @note Returns error if kernel_size is invalid (even or < 3).
   * @note Returns error if input image is empty.
   * @note Output image has same dimensions and channels as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Validate kernel size (must be odd and >= 3).
   * @return True if valid, false otherwise.
   */
  bool is_valid_kernel_size() const noexcept;

  /**
   * @brief Apply horizontal blur pass.
   * @param input Source image data.
   * @param output Destination buffer.
   * @param width Image width.
   * @param height Image height.
   * @param channels Number of channels.
   * @param stride Row stride in bytes.
   */
  void apply_horizontal_pass(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t channels,
      uint32_t stride) const noexcept;

  /**
   * @brief Apply vertical blur pass.
   * @param input Source image data (from horizontal pass).
   * @param output Destination buffer.
   * @param width Image width.
   * @param height Image height.
   * @param channels Number of channels.
   * @param stride Row stride in bytes.
   */
  void apply_vertical_pass(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t channels,
      uint32_t stride) const noexcept;

  const int kernel_size_;  ///< Blur kernel size (odd, >= 3).
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__BOX_BLUR_HPP_
