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

#ifndef IMAGEFILTER__IO__FORMAT_ADAPTER_HPP_
#define IMAGEFILTER__IO__FORMAT_ADAPTER_HPP_

#include <string>

#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::io {

/**
 * @brief Abstract interface for image format adapters.
 *
 * FormatAdapter provides a unified interface for reading and writing images
 * in various formats (PNG, JPEG, BMP, Raw, etc.). All adapters must be:
 * - Thread-safe: Multiple threads can safely call read/write concurrently
 * - Stateless: No internal state that changes between operations
 * - Exception-free: All errors reported via Result<T> return types
 *
 * Implementations must handle:
 * - File I/O errors (not found, read/write failures)
 * - Format-specific decoding/encoding errors
 * - Color space conversions (BGR → RGB, etc.)
 * - Invalid image dimensions or corrupted data
 *
 * Thread-safety guarantee: Concrete adapters must be safe to use from
 * multiple threads without external synchronization.
 */
class FormatAdapter {
 public:
  /**
   * @brief Virtual destructor for proper cleanup of derived classes.
   */
  virtual ~FormatAdapter() = default;

  /**
   * @brief Read an image from a file.
   *
   * Loads image data from the specified file path, decodes it according to
   * the format, and returns an Image object with pixel data in RGB or
   * Grayscale color space.
   *
   * Color space handling:
   * - Must convert BGR to RGB if format uses BGR ordering
   * - Must preserve original bit depth where possible
   * - Should auto-detect color space from file metadata
   *
   * @param path Absolute or relative file path to read from.
   * @return Result<core::Image> containing the loaded image on success,
   *         or an Error with appropriate ErrorCode on failure:
   *         - kFileNotFound: File does not exist
   *         - kFileReadError: Cannot read file or I/O error
   *         - kUnsupportedFormat: File format not supported by this adapter
   *         - kInvalidImageDimensions: Image has invalid dimensions
   *         - kOperationFailed: Decoding failed or corrupted data
   */
  virtual core::Result<core::Image> read(const std::string& path) const = 0;

  /**
   * @brief Write an image to a file.
   *
   * Encodes the provided Image object according to the format and writes it
   * to the specified file path. Existing files will be overwritten.
   *
   * Color space handling:
   * - Must convert RGB to BGR if format requires BGR ordering
   * - Must handle both RGB (3 channels) and Grayscale (1 channel)
   * - Should preserve image quality where possible
   *
   * @param img The Image to write (must not be empty).
   * @param path Absolute or relative file path to write to.
   * @return Result<void> indicating success (has_value() == true) or
   *         an Error with appropriate ErrorCode on failure:
   *         - kInvalidArgument: Image is empty or path is invalid
   *         - kFileWriteError: Cannot write file or I/O error
   *         - kOperationFailed: Encoding failed
   */
  virtual core::Result<void> write(
      const core::Image& img,
      const std::string& path
  ) const = 0;

  // Delete copy operations (interface should not be copied)
  FormatAdapter(const FormatAdapter&) = delete;
  FormatAdapter& operator=(const FormatAdapter&) = delete;

  // Allow move operations (for derived classes)
  FormatAdapter(FormatAdapter&&) noexcept = default;
  FormatAdapter& operator=(FormatAdapter&&) noexcept = default;

 protected:
  /**
   * @brief Protected default constructor.
   * Only derived classes can construct FormatAdapter.
   */
  FormatAdapter() = default;
};

}  // namespace imagefilter::io

#endif  // IMAGEFILTER__IO__FORMAT_ADAPTER_HPP_
