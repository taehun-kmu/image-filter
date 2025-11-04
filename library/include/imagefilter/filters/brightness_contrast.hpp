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

#ifndef IMAGEFILTER__FILTERS__BRIGHTNESS_CONTRAST_HPP_
#define IMAGEFILTER__FILTERS__BRIGHTNESS_CONTRAST_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Brightness and contrast adjustment filter.
 *
 * Adjusts image brightness and contrast using a linear transformation:
 *   output = alpha * input + beta
 *
 * Where:
 * - alpha controls contrast (derived from contrast parameter)
 * - beta controls brightness (derived from brightness parameter)
 *
 * Parameters:
 * - brightness: [-100, 100], 0 = no change
 * - contrast: [-100, 100], 0 = no change
 *
 * Output values are clamped to [0, 255] range.
 *
 * Example usage:
 * @code
 * BrightnessContrast adjust(20, 10);  // +20 brightness, +10 contrast
 * Result<Image> result = adjust.apply(input_image);
 * @endcode
 */
class BrightnessContrast : public core::IFilter {
 public:
  /**
   * @brief Construct a BrightnessContrast filter.
   *
   * @param brightness Brightness adjustment [-100, 100] (default 0).
   *                   Positive values increase brightness.
   *                   Negative values decrease brightness.
   * @param contrast Contrast adjustment [-100, 100] (default 0).
   *                 Positive values increase contrast.
   *                 Negative values decrease contrast.
   */
  explicit BrightnessContrast(int brightness = 0, int contrast = 0) noexcept;

  /**
   * @brief Apply brightness and contrast adjustment to the input image.
   *
   * Applies linear transformation: output = alpha * input + beta
   * Where alpha and beta are computed from contrast and brightness parameters.
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing adjusted image or error.
   *
   * @note Returns error if input is empty.
   * @note Returns error if parameters are out of range.
   * @note Output has same dimensions and channels as input.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Validate brightness parameter.
   * @return True if valid, false otherwise.
   */
  bool is_valid_brightness() const noexcept;

  /**
   * @brief Validate contrast parameter.
   * @return True if valid, false otherwise.
   */
  bool is_valid_contrast() const noexcept;

  /**
   * @brief Compute alpha (contrast multiplier) from contrast parameter.
   * @return Alpha value.
   */
  double compute_alpha() const noexcept;

  /**
   * @brief Compute beta (brightness offset) from brightness parameter.
   * @return Beta value.
   */
  double compute_beta() const noexcept;

  /**
   * @brief Clamp value to [0, 255] range.
   * @param value Input value.
   * @return Clamped value as uint8_t.
   */
  static uint8_t clamp(int value) noexcept;

  const int brightness_;  ///< Brightness adjustment [-100, 100].
  const int contrast_;    ///< Contrast adjustment [-100, 100].
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__BRIGHTNESS_CONTRAST_HPP_
