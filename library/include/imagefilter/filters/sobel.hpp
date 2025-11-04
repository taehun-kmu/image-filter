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

#ifndef IMAGEFILTER__FILTERS__SOBEL_HPP_
#define IMAGEFILTER__FILTERS__SOBEL_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Sobel edge detection filter with gradient computation.
 *
 * Applies Sobel operator to detect edges using gradient-based approach.
 * Computes gradients in horizontal (Gx) and vertical (Gy) directions,
 * then combines them to produce edge magnitude and optionally direction.
 *
 * Sobel kernels:
 * Gx: [-1  0  1]    Gy: [-1 -2 -1]
 *     [-2  0  2]        [ 0  0  0]
 *     [-1  0  1]        [ 1  2  1]
 *
 * Edge magnitude: sqrt(Gx² + Gy²)
 * Edge direction: atan2(Gy, Gx) (optional)
 *
 * Example usage:
 * @code
 * Sobel filter(true);  // Compute direction
 * Result<Image> result = filter.apply(input_image);
 * @endcode
 */
class Sobel : public core::IFilter {
 public:
  /**
   * @brief Construct a Sobel filter.
   *
   * @param compute_direction Currently unused (for future expansion).
   *                          Default is false.
   *
   * @note Output is always grayscale (1 channel) containing edge magnitude.
   * @note Gradient direction information is computed internally but not stored
   *       in output (available for use by other filters like Canny).
   */
  explicit Sobel(bool compute_direction = false) noexcept;

  /**
   * @brief Apply Sobel edge detection to the input image.
   *
   * Performs the following steps:
   * 1. Convert to grayscale if input is RGB
   * 2. Compute Gx using horizontal Sobel kernel
   * 3. Compute Gy using vertical Sobel kernel
   * 4. Calculate magnitude: sqrt(Gx² + Gy²)
   * 5. Optionally calculate direction: atan2(Gy, Gx)
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing edge image or error.
   *
   * @note Returns error if input image is empty.
   * @note Output is always grayscale (1 channel).
   * @note Uses SIMD for gradient computation when available.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Convert RGB image to grayscale.
   * @param rgb RGB image data.
   * @param grayscale Output grayscale buffer.
   * @param width Image width.
   * @param height Image height.
   * @param rgb_stride RGB row stride.
   * @param gray_stride Grayscale row stride.
   */
  void convert_to_grayscale(
      const uint8_t* rgb,
      uint8_t* grayscale,
      uint32_t width,
      uint32_t height,
      uint32_t rgb_stride,
      uint32_t gray_stride) const noexcept;

  /**
   * @brief Apply Sobel gradient computation.
   * @param input Grayscale input data.
   * @param output Output buffer (magnitude or magnitude+direction).
   * @param width Image width.
   * @param height Image height.
   * @param stride Row stride.
   * @param output_stride Output row stride.
   * @param output_channels Number of output channels (1 or 2).
   */
  void apply_sobel_gradients(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t stride,
      uint32_t output_stride,
      uint32_t output_channels) const noexcept;

  const bool compute_direction_;  ///< Whether to compute edge direction.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__SOBEL_HPP_
