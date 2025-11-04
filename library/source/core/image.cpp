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

#include "imagefilter/core/image.hpp"

#include <cstdlib>
#include <cstring>
#include <string>

namespace imagefilter::core {

Image::Image() noexcept
    : data_(nullptr, &std::free),
      width_(0),
      height_(0),
      channels_(0),
      stride_(0),
      size_(0) {}

Image::Image(uint32_t width, uint32_t height, uint32_t channels,
             std::unique_ptr<uint8_t, decltype(&std::free)> data,
             uint32_t stride, size_t size) noexcept
    : data_(std::move(data)),
      width_(width),
      height_(height),
      channels_(channels),
      stride_(stride),
      size_(size) {}

Result<Image> Image::Create(uint32_t width, uint32_t height,
                            uint32_t channels) noexcept {
  // Validate dimensions
  if (width == 0 || height == 0 || channels == 0) {
    return Result<Image>(Error(
        ErrorCode::kInvalidImageDimensions,
        "Image dimensions must be positive: width=" + std::to_string(width) +
            ", height=" + std::to_string(height) +
            ", channels=" + std::to_string(channels)
    ));
  }

  // Validate channel count
  if (channels != 1 && channels != 3) {
    return Result<Image>(Error(
        ErrorCode::kInvalidImageDimensions,
        "Only 1 (Grayscale) or 3 (RGB) channels supported, got: " +
            std::to_string(channels)
    ));
  }

  // Calculate stride (bytes per row)
  uint32_t stride = width * channels;

  // Calculate total buffer size
  size_t size = static_cast<size_t>(stride) * height;

  // Allocate 64-byte aligned memory for cache efficiency
  constexpr size_t kCacheLineSize = 64;

  void* raw_ptr = std::aligned_alloc(kCacheLineSize, size);

  if (raw_ptr == nullptr) {
    return Result<Image>(Error(
        ErrorCode::kMemoryAllocationFailed,
        "Failed to allocate image buffer of size " + std::to_string(size)
    ));
  }

  // Zero-initialize the memory
  std::memset(raw_ptr, 0, size);

  // Create unique_ptr with custom deleter
  std::unique_ptr<uint8_t, decltype(&std::free)> data(
      static_cast<uint8_t*>(raw_ptr), &std::free);

  // Construct and return Image via private constructor
  return Result<Image>(
      Image(width, height, channels, std::move(data), stride, size));
}

Image::Image(Image&& other) noexcept
    : data_(std::move(other.data_)),
      width_(other.width_),
      height_(other.height_),
      channels_(other.channels_),
      stride_(other.stride_),
      size_(other.size_) {
  // Reset the moved-from object to empty state
  other.width_ = 0;
  other.height_ = 0;
  other.channels_ = 0;
  other.stride_ = 0;
  other.size_ = 0;
}

Image& Image::operator=(Image&& other) noexcept {
  if (this != &other) {
    // Move data and metadata
    data_ = std::move(other.data_);
    width_ = other.width_;
    height_ = other.height_;
    channels_ = other.channels_;
    stride_ = other.stride_;
    size_ = other.size_;

    // Reset the moved-from object to empty state
    other.width_ = 0;
    other.height_ = 0;
    other.channels_ = 0;
    other.stride_ = 0;
    other.size_ = 0;
  }
  return *this;
}

}  // namespace imagefilter::core
