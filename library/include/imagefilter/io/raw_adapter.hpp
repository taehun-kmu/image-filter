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

#ifndef IMAGEFILTER__IO__RAW_ADAPTER_HPP_
#define IMAGEFILTER__IO__RAW_ADAPTER_HPP_

#include <string>
#include <cstdint>

#include "imagefilter/io/format_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::io {

/**
 * @brief FormatAdapter implementation for raw pixel data.
 *
 * RawAdapter provides reading and writing of uncompressed raw pixel buffers.
 * Useful for memory-mapped files, interop with other systems, or testing.
 *
 * Features:
 * - Zero-copy loading from memory buffers
 * - Raw pixel data dump (no headers, no compression)
 * - Explicit width/height/channel specification required
 * - Thread-safe, stateless implementation
 *
 * File format:
 * - No header, just raw pixel bytes
 * - Row-major layout: [R,G,B, R,G,B, ...] for RGB
 * - Stride equals width * channels (tightly packed)
 * - Requires external metadata (width, height, channels)
 *
 * Usage:
 * - read(): Reads raw bytes assuming tight packing, requires dimensions
 * - write(): Writes raw pixel buffer with no metadata
 * - loadFromBuffer(): Load directly from memory buffer (zero-copy)
 */
class RawAdapter : public FormatAdapter {
 public:
  /**
   * @brief Default constructor.
   */
  RawAdapter() = default;

  /**
   * @brief Constructor with image dimensions for read operations.
   * @param width Image width in pixels.
   * @param height Image height in pixels.
   * @param channels Number of color channels (1 or 3).
   */
  RawAdapter(uint32_t width, uint32_t height, uint32_t channels) noexcept
      : width_(width), height_(height), channels_(channels) {}

  ~RawAdapter() override = default;

  // Move operations
  RawAdapter(RawAdapter&&) noexcept = default;
  RawAdapter& operator=(RawAdapter&&) noexcept = default;

  /**
   * @brief Read raw pixel data from file.
   *
   * Reads raw bytes from file and interprets as tightly-packed pixel data.
   * Requires dimensions to be set via constructor or setDimensions().
   *
   * @param path File path to raw pixel data.
   * @return Result<core::Image> containing the loaded image or error:
   *         - kInvalidArgument: Dimensions not set or path empty
   *         - kFileNotFound: File does not exist
   *         - kFileReadError: Cannot read file or I/O error
   *         - kOperationFailed: File size mismatch with expected dimensions
   */
  core::Result<core::Image> read(const std::string& path) const override;

  /**
   * @brief Write raw pixel data to file.
   *
   * Writes raw pixel buffer to file with no headers or metadata.
   * Output is tightly-packed row-major pixel data.
   *
   * @param img Image to write.
   * @param path File path to write raw data to.
   * @return Result<void> indicating success or error:
   *         - kInvalidArgument: Image is empty or path empty
   *         - kFileWriteError: Cannot write file or I/O error
   */
  core::Result<void> write(
      const core::Image& img,
      const std::string& path
  ) const override;

  /**
   * @brief Load image from memory buffer (zero-copy).
   *
   * Creates an Image by copying from the provided memory buffer.
   * Buffer must contain tightly-packed row-major pixel data.
   *
   * @param data Pointer to pixel buffer.
   * @param size Size of buffer in bytes.
   * @param width Image width in pixels.
   * @param height Image height in pixels.
   * @param channels Number of color channels (1 or 3).
   * @return Result<core::Image> containing the loaded image or error:
   *         - kInvalidArgument: Invalid parameters or null buffer
   *         - kOperationFailed: Buffer size mismatch
   */
  static core::Result<core::Image> loadFromBuffer(
      const uint8_t* data,
      size_t size,
      uint32_t width,
      uint32_t height,
      uint32_t channels
  );

  /**
   * @brief Set dimensions for subsequent read operations.
   * @param width Image width in pixels.
   * @param height Image height in pixels.
   * @param channels Number of color channels (1 or 3).
   */
  void setDimensions(uint32_t width, uint32_t height, uint32_t channels)
      noexcept {
    width_ = width;
    height_ = height;
    channels_ = channels;
  }

  /**
   * @brief Get configured width.
   */
  uint32_t width() const noexcept { return width_; }

  /**
   * @brief Get configured height.
   */
  uint32_t height() const noexcept { return height_; }

  /**
   * @brief Get configured channels.
   */
  uint32_t channels() const noexcept { return channels_; }

 private:
  uint32_t width_{0};
  uint32_t height_{0};
  uint32_t channels_{0};
};

}  // namespace imagefilter::io

#endif  // IMAGEFILTER__IO__RAW_ADAPTER_HPP_
