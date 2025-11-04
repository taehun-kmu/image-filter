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

#ifndef IMAGEFILTER__FILTERS__MEDIAN_HPP_
#define IMAGEFILTER__FILTERS__MEDIAN_HPP_

#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::filters {

/**
 * @brief Median filter for noise removal while preserving edges.
 *
 * Applies median filtering to an image by replacing each pixel with the
 * median value from its neighborhood window. Median filtering is particularly
 * effective at removing salt-and-pepper noise while preserving edges better
 * than linear blur filters.
 *
 * This implementation uses a histogram-based approach for efficient median
 * finding, with column-wise histogram updates to minimize recomputation.
 *
 * Edge pixels are handled using replicate padding (border pixels are repeated).
 *
 * Example usage:
 * @code
 * Median filter(5);  // 5x5 window
 * Result<Image> result = filter.apply(input_image);
 * @endcode
 */
class Median : public core::IFilter {
 public:
  /**
   * @brief Construct a Median filter with specified window size.
   *
   * @param window_size Size of the median window (must be odd and >= 3).
   *                    Default is 3 for a 3x3 window.
   *
   * @note The window size must be odd. Even values will be rejected during
   *       construction validation.
   * @note Larger windows remove more noise but also blur more detail.
   */
  explicit Median(int window_size = 3) noexcept;

  /**
   * @brief Apply median filter to the input image.
   *
   * For each pixel, computes the median value within the window and replaces
   * the pixel with this median. Uses histogram-based median finding for
   * efficiency.
   *
   * @param input Input image (must be non-empty).
   * @return Result<Image> containing filtered image or error.
   *
   * @note Returns error if window_size is invalid (even or < 3).
   * @note Returns error if input image is empty.
   * @note Output image has same dimensions and channels as input.
   * @note Processes each channel independently for multi-channel images.
   */
  core::Result<core::Image> apply(const core::Image& input) const override;

 private:
  /**
   * @brief Validate window size (must be odd and >= 3).
   * @return True if valid, false otherwise.
   */
  bool is_valid_window_size() const noexcept;

  /**
   * @brief Apply median filter to a single channel.
   * @param input Source image data.
   * @param output Destination buffer.
   * @param width Image width.
   * @param height Image height.
   * @param channels Number of channels.
   * @param stride Row stride in bytes.
   * @param channel Channel index to process.
   */
  void apply_median_channel(
      const uint8_t* input,
      uint8_t* output,
      uint32_t width,
      uint32_t height,
      uint32_t channels,
      uint32_t stride,
      uint32_t channel) const noexcept;

  /**
   * @brief Find median value from histogram.
   * @param histogram Histogram of pixel values (256 bins).
   * @param window_area Total number of pixels in window.
   * @return Median pixel value (0-255).
   */
  static uint8_t find_median_from_histogram(
      const int* histogram,
      int window_area) noexcept;

  const int window_size_;  ///< Median window size (odd, >= 3).
};

}  // namespace imagefilter::filters

#endif  // IMAGEFILTER__FILTERS__MEDIAN_HPP_
