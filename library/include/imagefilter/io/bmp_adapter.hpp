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

#ifndef IMAGEFILTER__IO__BMP_ADAPTER_HPP_
#define IMAGEFILTER__IO__BMP_ADAPTER_HPP_

#include <string>

#include "imagefilter/io/format_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::io {

/**
 * @brief FormatAdapter implementation for BMP image format.
 *
 * BmpAdapter provides reading and writing of BMP images using OpenCV.
 * Supports RGB and Grayscale color spaces with automatic BGR↔RGB conversion.
 *
 * Features:
 * - Uncompressed BMP format (lossless)
 * - Support for 24-bit RGB and 8-bit Grayscale BMPs
 * - Automatic color space detection and conversion
 * - Thread-safe, stateless implementation
 *
 * Color space handling:
 * - OpenCV reads BMPs in BGR format, automatically converted to RGB
 * - Writes RGB images by converting to BGR for OpenCV
 * - Grayscale images are handled natively
 * - RGBA/32-bit BMPs are converted to RGB (alpha channel discarded)
 */
class BmpAdapter : public FormatAdapter {
 public:
  /**
   * @brief Default constructor.
   */
  BmpAdapter() = default;

  ~BmpAdapter() override = default;

  // Move operations
  BmpAdapter(BmpAdapter&&) noexcept = default;
  BmpAdapter& operator=(BmpAdapter&&) noexcept = default;

  /**
   * @brief Read a BMP image from file.
   *
   * Loads the BMP file, decodes it, and converts to RGB or Grayscale.
   * Supports 24-bit and 32-bit BMPs. Alpha channels are automatically removed.
   *
   * @param path File path to BMP image.
   * @return Result<core::Image> containing the loaded image or error:
   *         - kFileNotFound: File does not exist
   *         - kFileReadError: Cannot read file or I/O error
   *         - kUnsupportedFormat: File is not a valid BMP
   *         - kInvalidImageDimensions: Image has zero or negative dimensions
   *         - kOperationFailed: Decoding failed
   */
  core::Result<core::Image> read(const std::string& path) const override;

  /**
   * @brief Write a BMP image to file.
   *
   * Encodes the image as 24-bit BMP (RGB) or 8-bit BMP (Grayscale).
   * RGB images are converted to BGR for OpenCV. Existing files are overwritten.
   *
   * @param img Image to write (must be 1 or 3 channels).
   * @param path File path to write BMP to.
   * @return Result<void> indicating success or error:
   *         - kInvalidArgument: Image is empty or invalid channel count
   *         - kFileWriteError: Cannot write file or I/O error
   *         - kOperationFailed: Encoding failed
   */
  core::Result<void> write(
      const core::Image& img,
      const std::string& path
  ) const override;
};

}  // namespace imagefilter::io

#endif  // IMAGEFILTER__IO__BMP_ADAPTER_HPP_
