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

#ifndef IMAGEFILTER__FILTERS__GAUSSIAN_BLUR_HPP_
#define IMAGEFILTER__FILTERS__GAUSSIAN_BLUR_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Gaussian blur filter using separable convolution.
 *
 * Applies a Gaussian blur to an image using a separable kernel optimization.
 * The Gaussian kernel provides smooth falloff and high-quality blur based on
 * the Gaussian distribution. The blur is applied in two passes: horizontal
 * then vertical, reducing complexity from O(k²) to O(2k) per pixel.
 *
 * The Gaussian kernel is generated using the formula:
 * kernel[i] = exp(-(x^2)/(2*sigma^2)) / (sigma * sqrt(2*pi))
 *
 * Edge pixels are handled using replicate padding (border pixels are repeated).
 *
 * Example usage:
 * @code
 * GaussianBlur blur(5, 1.0);  // 5x5 kernel with sigma=1.0
 * Result<Image> result = blur.apply(input_image);
 * @endcode
 */
class GaussianBlur : public core::IFilter {
 public:
  /**
   * @brief Construct a GaussianBlur filter with specified parameters.
   *
   * @param kernel_size Size of the blur kernel (must be odd and >= 3).
   *                    Default is 5 for a 5x5 kernel.
   * @param sigma Standard deviation of Gaussian distribution (must be > 0).
   *              Default is 1.0. Larger values produce stronger blur.
   *
   * @note The kernel size must be odd. Even values will be rejected during
   *       construction validation.
   * @note Sigma determines the spread of the Gaussian distribution.
   *       Rule of thumb: kernel_size should be at least 3*sigma.
   */
  explicit GaussianBlur(int kernel_size = 5, double sigma = 1.0) noexcept;

  /**
   * @brief Apply Gaussian blur to the input image.
   *
   * Performs separable Gaussian blur convolution:
   * 1. Generate 1D Gaussian kernel from sigma
   * 2. Horizontal pass: blur each row with Gaussian kernel
   * 3. Vertical pass: blur each column of the horizontal result
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing blurred image or error.
   *
   * @note Returns error if kernel_size is invalid (even or < 3).
   * @note Returns error if sigma is invalid (<= 0).
   * @note Returns error if input image is empty.
   * @note Output image has same dimensions and channels as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Validate parameters (kernel_size must be odd and >= 3, sigma > 0).
   * @return True if valid, false otherwise.
   */
  bool is_valid_parameters() const noexcept;

  /**
   * @brief Generate 1D Gaussian kernel based on sigma.
   * @param kernel Output buffer for kernel coefficients.
   */
  void generate_gaussian_kernel(float* kernel) const noexcept;

  /**
   * @brief Apply horizontal blur pass with Gaussian kernel.
   * @param input Source image data.
   * @param output Destination buffer.
   * @param width Image width.
   * @param height Image height.
   * @param channels Number of channels.
   * @param stride Row stride in bytes.
   * @param kernel Gaussian kernel coefficients.
   */
  void apply_horizontal_pass(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t channels,
      uint32_t stride,
      const float* kernel) const noexcept;

  /**
   * @brief Apply vertical blur pass with Gaussian kernel.
   * @param input Source image data (from horizontal pass).
   * @param output Destination buffer.
   * @param width Image width.
   * @param height Image height.
   * @param channels Number of channels.
   * @param stride Row stride in bytes.
   * @param kernel Gaussian kernel coefficients.
   */
  void apply_vertical_pass(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t channels,
      uint32_t stride,
      const float* kernel) const noexcept;

  const int kernel_size_;     ///< Blur kernel size (odd, >= 3).
  const double sigma_;         ///< Standard deviation of Gaussian distribution.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__GAUSSIAN_BLUR_HPP_
