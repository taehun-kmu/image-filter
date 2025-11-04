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

#ifndef IMAGEFILTER__FILTERS__CANNY_HPP_
#define IMAGEFILTER__FILTERS__CANNY_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

#include <vector>
#include <utility>

namespace imagefilter::filters {

/**
 * @brief Canny edge detection filter with multi-stage processing.
 *
 * Implements the Canny edge detection algorithm with the following stages:
 * 1. Noise reduction using Gaussian blur
 * 2. Gradient computation using Sobel operator (magnitude and direction)
 * 3. Non-maximum suppression to thin edges
 * 4. Double thresholding to classify edges (strong, weak, none)
 * 5. Edge tracking by hysteresis to connect weak edges to strong edges
 *
 * The Canny algorithm is one of the most robust edge detection methods,
 * providing good detection, localization, and minimal false responses.
 *
 * Example usage:
 * @code
 * Canny filter(50, 150);  // Low threshold 50, high threshold 150
 * Result<Image> result = filter.apply(input_image);
 * @endcode
 */
class Canny : public core::IFilter {
 public:
  /**
   * @brief Construct a Canny edge detector with specified thresholds.
   *
   * @param low_threshold Lower threshold for edge detection (default 50).
   *                      Pixels below this are not edges.
   * @param high_threshold Upper threshold for edge detection (default 150).
   *                       Pixels above this are strong edges.
   *
   * @note Weak edges (between low and high threshold) are kept only if
   *       connected to strong edges (hysteresis).
   * @note Recommended ratio: high_threshold = 2 to 3 × low_threshold.
   */
  explicit Canny(double low_threshold = 50.0, double high_threshold = 150.0) noexcept;

  /**
   * @brief Apply Canny edge detection to the input image.
   *
   * Performs the following steps:
   * 1. Apply Gaussian blur with radius 5, sigma 1.0
   * 2. Compute Sobel gradients (magnitude and direction)
   * 3. Apply non-maximum suppression along gradient direction
   * 4. Apply double thresholding (strong > high, weak in [low, high], none < low)
   * 5. Perform edge tracking by hysteresis (trace weak edges from strong edges)
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing edge map (binary grayscale) or error.
   *
   * @note Returns error if input image is empty.
   * @note Output is grayscale (1 channel): 255 for edges, 0 for non-edges.
   * @note Converts RGB input to grayscale internally.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Apply Gaussian blur for noise reduction.
   * @param input Input image.
   * @return Result<Image> containing blurred image or error.
   */
  core::Result<core::Image> apply_gaussian_blur(const core::Image& input) const;

  /**
   * @brief Compute Sobel gradients (magnitude and direction).
   * @param input Grayscale input image.
   * @param magnitude Output gradient magnitude buffer.
   * @param direction Output gradient direction buffer (in radians).
   * @param width Image width.
   * @param height Image height.
   * @param stride Row stride.
   */
  void compute_gradients(
      const uint8_t* input,
      float* magnitude,
      float* direction,
      uint32_t width,
      uint32_t height,
      uint32_t stride) const noexcept;

  /**
   * @brief Apply non-maximum suppression to thin edges.
   * @param magnitude Gradient magnitude.
   * @param direction Gradient direction (in radians).
   * @param suppressed Output suppressed magnitude.
   * @param width Image width.
   * @param height Image height.
   */
  void non_maximum_suppression(
      const float* magnitude,
      const float* direction,
      float* suppressed,
      uint32_t width,
      uint32_t height) const noexcept;

  /**
   * @brief Apply double thresholding to classify edges.
   * @param suppressed Suppressed gradient magnitude.
   * @param edges Output edge classification (0 = none, 128 = weak, 255 = strong).
   * @param width Image width.
   * @param height Image height.
   */
  void double_threshold(
      const float* suppressed,
      uint8_t* edges,
      uint32_t width,
      uint32_t height) const noexcept;

  /**
   * @brief Perform edge tracking by hysteresis.
   * @param edges Edge classification buffer (in/out: 0 = none, 128 = weak, 255 = strong).
   * @param width Image width.
   * @param height Image height.
   */
  void edge_tracking_by_hysteresis(
      uint8_t* edges,
      uint32_t width,
      uint32_t height) const noexcept;

  const double low_threshold_;   ///< Lower threshold for edge detection.
  const double high_threshold_;  ///< Upper threshold for edge detection.
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__CANNY_HPP_
