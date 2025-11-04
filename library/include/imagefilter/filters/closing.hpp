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

#ifndef IMAGEFILTER__FILTERS__CLOSING_HPP_
#define IMAGEFILTER__FILTERS__CLOSING_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Morphological closing filter.
 *
 * Closing is a compound morphological operation that performs dilation
 * followed by erosion using the same structuring element. It is useful
 * for filling small holes and gaps while preserving the shape and size
 * of larger objects.
 *
 * Closing = Dilation ∘ Erosion
 *
 * Properties:
 * - Fills small dark holes (pepper noise)
 * - Connects nearby objects
 * - Smooths object contours
 * - Closes small gaps in contours
 * - Preserves approximate shape and size of larger objects
 *
 * Supported structuring element shapes:
 * - Rect: Rectangular kernel
 * - Circle: Circular kernel
 * - Cross: Cross-shaped kernel
 *
 * Example usage:
 * @code
 * Closing filter(3, Closing::Shape::Rect);  // 3x3 rectangular kernel
 * Result<Image> result = filter.apply(input_image);
 * @endcode
 */
class Closing : public core::IFilter {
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
   * @brief Construct a Closing filter with specified parameters.
   *
   * @param kernel_size Size of the structuring element (must be odd and >= 3).
   *                    Default is 3.
   * @param shape Shape of the structuring element (Rect, Circle, or Cross).
   *              Default is Rect.
   *
   * @note kernel_size must be odd to ensure symmetry.
   * @note Same kernel size and shape are used for both dilation and erosion.
   */
  explicit Closing(int kernel_size = 3, Shape shape = Shape::Rect) noexcept;

  /**
   * @brief Apply closing to the input image.
   *
   * Performs dilation followed by erosion:
   * 1. Apply dilation with specified kernel to fill gaps and holes
   * 2. Apply erosion with same kernel to restore object size
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing closed image or error.
   *
   * @note Returns error if input image is empty.
   * @note Returns error if kernel_size is invalid (even or < 3).
   * @note Handles multi-channel images (processes each channel independently).
   * @note Uses move semantics for efficient intermediate image handling.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  const int kernel_size_;  ///< Size of the structuring element.
  const Shape shape_;      ///< Shape of the structuring element.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__CLOSING_HPP_
