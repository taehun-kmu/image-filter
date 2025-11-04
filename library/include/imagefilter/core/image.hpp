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

#ifndef IMAGEFILTER__CORE__IMAGE_HPP_
#define IMAGEFILTER__CORE__IMAGE_HPP_

#include <cstddef>
#include <cstdint>
#include <memory>

#include "imagefilter/core/result.hpp"

namespace imagefilter::core {

/**
 * @brief Unified in-memory image representation.
 *
 * Stores pixel data in contiguous row-major memory layout optimized for
 * SIMD operations and cache locality. Supports RGB and Grayscale color spaces.
 *
 * Memory is 64-byte aligned for cache efficiency. Uses RAII for automatic
 * resource management. Move-only type (copy operations deleted).
 */
class Image {
 public:
  /**
   * @brief Default constructor creating an empty image.
   */
  Image() noexcept;

  /**
   * @brief Factory method to create an image with specified dimensions.
   * @param width Image width in pixels (must be > 0).
   * @param height Image height in pixels (must be > 0).
   * @param channels Number of color channels (1 for Grayscale, 3 for RGB).
   * @return Result<Image> containing either the created image or an Error.
   */
  static Result<Image> Create(uint32_t width, uint32_t height, uint32_t channels) noexcept;

  // Delete copy operations (move-only type)
  Image(const Image&) = delete;
  Image& operator=(const Image&) = delete;

  // Move operations
  Image(Image&& other) noexcept;
  Image& operator=(Image&& other) noexcept;

  ~Image() = default;

  /**
   * @brief Get read-only access to pixel data.
   * @return Const pointer to pixel data buffer.
   */
  const uint8_t* data() const noexcept { return data_.get(); }

  /**
   * @brief Get mutable access to pixel data.
   * @return Pointer to pixel data buffer.
   */
  uint8_t* data() noexcept { return data_.get(); }

  /**
   * @brief Get image width in pixels.
   * @return Width in pixels.
   */
  uint32_t width() const noexcept { return width_; }

  /**
   * @brief Get image height in pixels.
   * @return Height in pixels.
   */
  uint32_t height() const noexcept { return height_; }

  /**
   * @brief Get number of color channels.
   * @return Channel count (1 for Grayscale, 3 for RGB).
   */
  uint32_t channels() const noexcept { return channels_; }

  /**
   * @brief Get stride (bytes per row).
   * @return Number of bytes per image row.
   */
  uint32_t stride() const noexcept { return stride_; }

  /**
   * @brief Get total buffer size in bytes.
   * @return Total size of pixel data buffer.
   */
  size_t size() const noexcept { return size_; }

  /**
   * @brief Check if image is empty (no allocated data).
   * @return True if image has no data, false otherwise.
   */
  bool empty() const noexcept { return data_ == nullptr; }

 private:
  /**
   * @brief Private constructor used by Create() factory method.
   * Initializes image with pre-allocated and validated parameters.
   */
  Image(uint32_t width, uint32_t height, uint32_t channels,
        std::unique_ptr<uint8_t, decltype(&std::free)> data,
        uint32_t stride, size_t size) noexcept;

  std::unique_ptr<uint8_t, decltype(&std::free)> data_;
  uint32_t width_;
  uint32_t height_;
  uint32_t channels_;
  uint32_t stride_;
  size_t size_;
};

}  // namespace imagefilter::core

#endif  // IMAGEFILTER__CORE__IMAGE_HPP_
