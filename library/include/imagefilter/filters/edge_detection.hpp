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

#ifndef IMAGEFILTER__FILTERS__EDGE_DETECTION_HPP_
#define IMAGEFILTER__FILTERS__EDGE_DETECTION_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Edge detection filter using Sobel gradients.
 *
 * Detects edges in an image by computing horizontal and vertical gradients
 * using Sobel kernels, then calculating gradient magnitude and applying
 * a threshold to produce a binary edge map.
 *
 * The Sobel kernels are:
 * Horizontal (Gx):        Vertical (Gy):
 *   [-1  0  1]              [-1 -2 -1]
 *   [-2  0  2]              [ 0  0  0]
 *   [-1  0  1]              [ 1  2  1]
 *
 * Gradient magnitude: sqrt(Gx² + Gy²)
 * Edge map: magnitude >= threshold ? 255 : 0
 *
 * Output is a grayscale image.
 *
 * Example usage:
 * @code
 * EdgeDetection edge_detect(100);  // threshold = 100
 * Result<Image> result = edge_detect.apply(input_image);
 * @endcode
 */
class EdgeDetection : public core::IFilter {
 public:
  /**
   * @brief Construct an EdgeDetection filter with specified threshold.
   *
   * @param threshold Edge magnitude threshold (default 128).
   *                  Gradients with magnitude >= threshold are marked as edges.
   *                  Range: [0, 255]
   */
  explicit EdgeDetection(uint8_t threshold = 128) noexcept;

  /**
   * @brief Apply edge detection to the input image.
   *
   * Process:
   * 1. Convert input to grayscale if needed
   * 2. Compute horizontal gradient (Gx) using Sobel kernel
   * 3. Compute vertical gradient (Gy) using Sobel kernel
   * 4. Calculate gradient magnitude: sqrt(Gx² + Gy²)
   * 5. Apply threshold to produce binary edge map
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing grayscale edge map or error.
   *
   * @note Returns error if input image is empty.
   * @note Output is always grayscale (1 channel).
   * @note Output has same dimensions as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Convert RGB pixel to grayscale using weighted sum.
   * @param r Red component.
   * @param g Green component.
   * @param b Blue component.
   * @return Grayscale value.
   */
  static uint8_t to_grayscale(uint8_t r, uint8_t g, uint8_t b) noexcept;

  /**
   * @brief Compute gradient magnitude and apply threshold.
   * @param gx Horizontal gradient.
   * @param gy Vertical gradient.
   * @return 255 if magnitude >= threshold, else 0.
   */
  uint8_t compute_edge(int gx, int gy) const noexcept;

  const uint8_t threshold_;  ///< Edge magnitude threshold.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__EDGE_DETECTION_HPP_
