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

#ifndef IMAGEFILTER__FILTERS__OPENING_HPP_
#define IMAGEFILTER__FILTERS__OPENING_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Morphological opening filter.
 *
 * Opening is a compound morphological operation that performs erosion
 * followed by dilation using the same structuring element. It is useful
 * for removing small objects and noise while preserving the shape and
 * size of larger objects.
 *
 * Opening = Erosion ∘ Dilation
 *
 * Properties:
 * - Removes small bright objects (salt noise)
 * - Smooths object contours
 * - Breaks narrow connections (isthmuses)
 * - Preserves approximate shape and size of larger objects
 *
 * Supported structuring element shapes:
 * - Rect: Rectangular kernel
 * - Circle: Circular kernel
 * - Cross: Cross-shaped kernel
 *
 * Example usage:
 * @code
 * Opening filter(3, Opening::Shape::Rect);  // 3x3 rectangular kernel
 * Result<Image> result = filter.apply(input_image);
 * @endcode
 */
class Opening : public core::IFilter {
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
   * @brief Construct an Opening filter with specified parameters.
   *
   * @param kernel_size Size of the structuring element (must be odd and >= 3).
   *                    Default is 3.
   * @param shape Shape of the structuring element (Rect, Circle, or Cross).
   *              Default is Rect.
   *
   * @note kernel_size must be odd to ensure symmetry.
   * @note Same kernel size and shape are used for both erosion and dilation.
   */
  explicit Opening(int kernel_size = 3, Shape shape = Shape::Rect) noexcept;

  /**
   * @brief Apply opening to the input image.
   *
   * Performs erosion followed by dilation:
   * 1. Apply erosion with specified kernel to remove small objects
   * 2. Apply dilation with same kernel to restore object size
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing opened image or error.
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

#endif  // IMAGEFILTER__FILTERS__OPENING_HPP_
