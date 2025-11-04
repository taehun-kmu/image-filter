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

#ifndef IMAGEFILTER__FILTERS__EROSION_HPP_
#define IMAGEFILTER__FILTERS__EROSION_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

#include <vector>
#include <utility>

namespace imagefilter::filters {

/**
 * @brief Morphological erosion filter.
 *
 * Erosion is a fundamental morphological operation that erodes away the
 * boundaries of foreground objects. It is useful for removing small white
 * noise, detaching connected objects, and shrinking objects.
 *
 * The erosion operation computes the minimum value in the structuring element
 * neighborhood for each pixel. For binary images, erosion removes pixels at
 * object boundaries.
 *
 * Supported structuring element shapes:
 * - Rect: Rectangular kernel (all pixels in kernel_size × kernel_size box)
 * - Circle: Circular kernel (pixels within circle of radius kernel_size/2)
 * - Cross: Cross-shaped kernel (horizontal and vertical lines through center)
 *
 * Example usage:
 * @code
 * Erosion filter(3, Erosion::Shape::Rect);  // 3x3 rectangular kernel
 * Result<Image> result = filter.apply(input_image);
 * @endcode
 */
class Erosion : public core::IFilter {
 public:
  /**
   * @brief Structuring element shape.
   */
  enum class Shape {
    Rect,    ///< Rectangular (box) structuring element.
    Circle,  ///< Circular structuring element.
    Cross    ///< Cross-shaped structuring element.
  };

  /**
   * @brief Construct an Erosion filter with specified parameters.
   *
   * @param kernel_size Size of the structuring element (must be odd and >= 3).
   *                    Default is 3.
   * @param shape Shape of the structuring element (Rect, Circle, or Cross).
   *              Default is Rect.
   *
   * @note kernel_size must be odd to ensure symmetry around center pixel.
   * @note Larger kernel_size produces stronger erosion effect.
   */
  explicit Erosion(int kernel_size = 3, Shape shape = Shape::Rect) noexcept;

  /**
   * @brief Apply erosion to the input image.
   *
   * For each pixel, computes the minimum value within the structuring element
   * neighborhood. This erodes away object boundaries in the image.
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing eroded image or error.
   *
   * @note Returns error if input image is empty.
   * @note Returns error if kernel_size is invalid (even or < 3).
   * @note Handles multi-channel images (processes each channel independently).
   * @note Uses replicate padding for border pixels.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Validate parameters (kernel_size must be odd and >= 3).
   * @return True if valid, false otherwise.
   */
  bool is_valid_parameters() const noexcept;

  /**
   * @brief Generate structuring element as list of (dx, dy) offsets.
   * @param offsets Output vector of offsets from center pixel.
   */
  void generate_structuring_element(
      std::vector<std::pair<int, int>>& offsets) const noexcept;

  /**
   * @brief Apply erosion to a single channel.
   * @param input Input data.
   * @param output Output buffer.
   * @param width Image width.
   * @param height Image height.
   * @param stride Row stride.
   * @param offsets Structuring element offsets.
   */
  void apply_erosion_single_channel(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t stride,
      const std::vector<std::pair<int, int>>& offsets) const noexcept;

  const int kernel_size_;  ///< Size of the structuring element.
  const Shape shape_;      ///< Shape of the structuring element.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__EROSION_HPP_
