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

#ifndef IMAGEFILTER__IO__COLOR_CONVERTER_HPP_
#define IMAGEFILTER__IO__COLOR_CONVERTER_HPP_

#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::io {

/**
 * @brief Utility class for color space conversions.
 *
 * ColorConverter provides static methods for converting images between
 * different color spaces (RGB, BGR, Grayscale, HSV).
 *
 * All conversions:
 * - Are stateless and thread-safe
 * - Return new Image objects (no in-place modification)
 * - Use standard conversion formulas or OpenCV where appropriate
 * - Preserve image dimensions
 * - Handle errors via Result<T> return types
 *
 * Supported conversions:
 * - RGB ↔ BGR (channel swapping)
 * - RGB → Grayscale (weighted sum: 0.299R + 0.587G + 0.114B)
 * - Grayscale → RGB (replicate grayscale to all channels)
 * - RGB ↔ HSV (using OpenCV cvtColor)
 */
class ColorConverter {
 public:
  // Static utility class - no instances
  ColorConverter() = delete;
  ~ColorConverter() = delete;
  ColorConverter(const ColorConverter&) = delete;
  ColorConverter& operator=(const ColorConverter&) = delete;

  /**
   * @brief Convert RGB to BGR (swap R and B channels).
   *
   * Swaps the red and blue channels of an RGB image.
   * Input must be 3-channel RGB image.
   *
   * @param input RGB image (3 channels).
   * @return Result<core::Image> with BGR image or error:
   *         - kInvalidArgument: Input is empty or not 3 channels
   */
  static core::Result<core::Image> rgbToBgr(const core::Image& input);

  /**
   * @brief Convert BGR to RGB (swap R and B channels).
   *
   * Swaps the red and blue channels of a BGR image.
   * Input must be 3-channel BGR image.
   *
   * @param input BGR image (3 channels).
   * @return Result<core::Image> with RGB image or error:
   *         - kInvalidArgument: Input is empty or not 3 channels
   */
  static core::Result<core::Image> bgrToRgb(const core::Image& input);

  /**
   * @brief Convert RGB to Grayscale.
   *
   * Converts RGB image to grayscale using standard weighted formula:
   * Gray = 0.299*R + 0.587*G + 0.114*B
   *
   * @param input RGB image (3 channels).
   * @return Result<core::Image> with grayscale image (1 channel) or error:
   *         - kInvalidArgument: Input is empty or not 3 channels
   */
  static core::Result<core::Image> rgbToGrayscale(const core::Image& input);

  /**
   * @brief Convert Grayscale to RGB.
   *
   * Converts grayscale image to RGB by replicating the gray value
   * to all three channels (R = G = B = Gray).
   *
   * @param input Grayscale image (1 channel).
   * @return Result<core::Image> with RGB image (3 channels) or error:
   *         - kInvalidArgument: Input is empty or not 1 channel
   */
  static core::Result<core::Image> grayscaleToRgb(const core::Image& input);

  /**
   * @brief Convert RGB to HSV.
   *
   * Converts RGB image to HSV color space using OpenCV.
   * Output channels: H (0-179), S (0-255), V (0-255).
   *
   * @param input RGB image (3 channels).
   * @return Result<core::Image> with HSV image (3 channels) or error:
   *         - kInvalidArgument: Input is empty or not 3 channels
   */
  static core::Result<core::Image> rgbToHsv(const core::Image& input);

  /**
   * @brief Convert HSV to RGB.
   *
   * Converts HSV image to RGB color space using OpenCV.
   * Input channels: H (0-179), S (0-255), V (0-255).
   *
   * @param input HSV image (3 channels).
   * @return Result<core::Image> with RGB image (3 channels) or error:
   *         - kInvalidArgument: Input is empty or not 3 channels
   */
  static core::Result<core::Image> hsvToRgb(const core::Image& input);
};

}  // namespace imagefilter::io

#endif  // IMAGEFILTER__IO__COLOR_CONVERTER_HPP_
