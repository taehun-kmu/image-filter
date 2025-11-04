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

#include "imagefilter/io/raw_adapter.hpp"

#include <cstring>
#include <fstream>
#include <vector>

namespace imagefilter::io {

core::Result<core::Image> RawAdapter::read(const std::string& path) const {
  // Validate path
  if (path.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Path cannot be empty"
    ));
  }

  // Validate dimensions are set
  if (width_ == 0 || height_ == 0 || channels_ == 0) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Dimensions must be set before reading raw data"
    ));
  }

  if (channels_ != 1 && channels_ != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Only 1 or 3 channels supported"
    ));
  }

  // Open file
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kFileNotFound,
        "File not found: " + path
    ));
  }

  // Get file size
  const std::streamsize file_size = file.tellg();
  file.seekg(0, std::ios::beg);

  // Calculate expected size
  const size_t expected_size = static_cast<size_t>(width_) *
                               static_cast<size_t>(height_) *
                               static_cast<size_t>(channels_);

  // Verify file size matches expected dimensions
  if (static_cast<size_t>(file_size) != expected_size) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kOperationFailed,
        "File size mismatch: expected " + std::to_string(expected_size) +
        " bytes, got " + std::to_string(file_size) + " bytes"
    ));
  }

  // Create Image object
  auto img_result = core::Image::Create(width_, height_, channels_);
  if (!img_result.has_value()) {
    return img_result;
  }

  core::Image img = std::move(img_result.value());

  // Read pixel data directly into image buffer
  if (!file.read(reinterpret_cast<char*>(img.data()),
                 static_cast<std::streamsize>(expected_size))) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kFileReadError,
        "Failed to read pixel data from file"
    ));
  }

  return core::Result<core::Image>(std::move(img));
}

core::Result<void> RawAdapter::write(
    const core::Image& img,
    const std::string& path
) const {
  // Validate inputs
  if (img.empty()) {
    return core::Result<void>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Image cannot be empty"
    ));
  }

  if (path.empty()) {
    return core::Result<void>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Path cannot be empty"
    ));
  }

  // Open file for writing
  std::ofstream file(path, std::ios::binary);
  if (!file.is_open()) {
    return core::Result<void>(core::Error(
        core::ErrorCode::kFileWriteError,
        "Failed to open file for writing: " + path
    ));
  }

  // Calculate data size (tightly packed, no padding)
  const size_t data_size = static_cast<size_t>(img.width()) *
                          static_cast<size_t>(img.height()) *
                          static_cast<size_t>(img.channels());

  // Write raw pixel data
  if (!file.write(reinterpret_cast<const char*>(img.data()),
                  static_cast<std::streamsize>(data_size))) {
    return core::Result<void>(core::Error(
        core::ErrorCode::kFileWriteError,
        "Failed to write pixel data to file"
    ));
  }

  return core::Result<void>();
}

core::Result<core::Image> RawAdapter::loadFromBuffer(
    const uint8_t* data,
    size_t size,
    uint32_t width,
    uint32_t height,
    uint32_t channels
) {
  // Validate inputs
  if (data == nullptr) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Buffer cannot be null"
    ));
  }

  if (width == 0 || height == 0) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Width and height must be greater than zero"
    ));
  }

  if (channels != 1 && channels != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Only 1 or 3 channels supported"
    ));
  }

  // Calculate expected size
  const size_t expected_size = static_cast<size_t>(width) *
                               static_cast<size_t>(height) *
                               static_cast<size_t>(channels);

  // Verify buffer size matches expected dimensions
  if (size != expected_size) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kOperationFailed,
        "Buffer size mismatch: expected " + std::to_string(expected_size) +
        " bytes, got " + std::to_string(size) + " bytes"
    ));
  }

  // Create Image object
  auto img_result = core::Image::Create(width, height, channels);
  if (!img_result.has_value()) {
    return img_result;
  }

  core::Image img = std::move(img_result.value());

  // Copy pixel data from buffer
  std::memcpy(img.data(), data, expected_size);

  return core::Result<core::Image>(std::move(img));
}

}  // namespace imagefilter::io
