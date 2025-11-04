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

#ifndef IMAGEFILTER__IO__JPEG_ADAPTER_HPP_
#define IMAGEFILTER__IO__JPEG_ADAPTER_HPP_

#include <string>
#include <cstdint>

#include "imagefilter/io/format_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::io {

/**
 * @brief FormatAdapter implementation for JPEG image format.
 *
 * JpegAdapter provides reading and writing of JPEG images using OpenCV.
 * Supports RGB and Grayscale color spaces with automatic BGR↔RGB conversion.
 *
 * Features:
 * - Lossy compression with configurable quality (1-100)
 * - Automatic color space detection and conversion
 * - Thread-safe, stateless implementation
 * - Default quality setting of 95 for high-quality output
 *
 * Color space handling:
 * - OpenCV reads JPEGs in BGR format, automatically converted to RGB
 * - Writes RGB images by converting to BGR for OpenCV
 * - Grayscale images are handled natively
 *
 * Quality parameter:
 * - Range: 1 (lowest) to 100 (highest)
 * - Default: 95 (high quality)
 * - Set via constructor
 */
class JpegAdapter : public FormatAdapter {
 public:
  /**
   * @brief Default constructor with quality 95.
   */
  JpegAdapter() noexcept : quality_(95) {}

  /**
   * @brief Constructor with custom quality setting.
   * @param quality JPEG quality (1-100), clamped to valid range.
   */
  explicit JpegAdapter(int quality) noexcept
      : quality_(clamp_quality(quality)) {}

  ~JpegAdapter() override = default;

  // Move operations
  JpegAdapter(JpegAdapter&&) noexcept = default;
  JpegAdapter& operator=(JpegAdapter&&) noexcept = default;

  /**
   * @brief Read a JPEG image from file.
   *
   * Loads the JPEG file, decodes it, and converts to RGB or Grayscale.
   *
   * @param path File path to JPEG image.
   * @return Result<core::Image> containing the loaded image or error:
   *         - kFileNotFound: File does not exist
   *         - kFileReadError: Cannot read file or I/O error
   *         - kUnsupportedFormat: File is not a valid JPEG
   *         - kInvalidImageDimensions: Image has zero or negative dimensions
   *         - kOperationFailed: Decoding failed
   */
  core::Result<core::Image> read(const std::string& path) const override;

  /**
   * @brief Write a JPEG image to file.
   *
   * Encodes the image as JPEG with the configured quality setting.
   * RGB images are converted to BGR for OpenCV. Existing files are overwritten.
   *
   * @param img Image to write (must be 1 or 3 channels).
   * @param path File path to write JPEG to.
   * @return Result<void> indicating success or error:
   *         - kInvalidArgument: Image is empty or invalid channel count
   *         - kFileWriteError: Cannot write file or I/O error
   *         - kOperationFailed: Encoding failed
   */
  core::Result<void> write(
      const core::Image& img,
      const std::string& path
  ) const override;

  /**
   * @brief Get current quality setting.
   * @return JPEG quality (1-100).
   */
  int quality() const noexcept { return quality_; }

 private:
  /**
   * @brief Clamp quality to valid range [1, 100].
   */
  static int clamp_quality(int quality) noexcept {
    if (quality < 1) return 1;
    if (quality > 100) return 100;
    return quality;
  }

  int quality_;
};

}  // namespace imagefilter::io

#endif  // IMAGEFILTER__IO__JPEG_ADAPTER_HPP_
