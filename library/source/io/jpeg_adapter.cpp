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

#include "imagefilter/io/jpeg_adapter.hpp"

#include <fstream>
#include <vector>
#include <opencv2/opencv.hpp>
#include <opencv2/imgcodecs.hpp>

namespace imagefilter::io {

core::Result<core::Image> JpegAdapter::read(const std::string& path) const {
  // Validate path
  if (path.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Path cannot be empty"
    ));
  }

  // Read image using OpenCV (reads in BGR or Grayscale)
  cv::Mat cv_img = cv::imread(path, cv::IMREAD_UNCHANGED);

  // Check if read succeeded
  if (cv_img.empty()) {
    // Try to determine if file exists or is unreadable
    std::ifstream file(path);
    if (!file.good()) {
      return core::Result<core::Image>(core::Error(
          core::ErrorCode::kFileNotFound,
          "File not found: " + path
      ));
    }
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kFileReadError,
        "Failed to read or decode JPEG: " + path
    ));
  }

  // Validate dimensions
  if (cv_img.rows <= 0 || cv_img.cols <= 0) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidImageDimensions,
        "Invalid image dimensions"
    ));
  }

  // Handle different channel counts and convert to RGB/Grayscale
  cv::Mat converted;
  uint32_t target_channels;

  if (cv_img.channels() == 1) {
    // Grayscale - use as-is
    converted = cv_img;
    target_channels = 1;
  } else if (cv_img.channels() == 3) {
    // BGR → RGB conversion
    cv::cvtColor(cv_img, converted, cv::COLOR_BGR2RGB);
    target_channels = 3;
  } else {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kUnsupportedFormat,
        "Unsupported channel count: " + std::to_string(cv_img.channels())
    ));
  }

  // Ensure continuous memory layout
  if (!converted.isContinuous()) {
    converted = converted.clone();
  }

  // Create Image object
  auto img_result = core::Image::Create(
      static_cast<uint32_t>(converted.cols),
      static_cast<uint32_t>(converted.rows),
      target_channels
  );

  if (!img_result.has_value()) {
    return img_result;
  }

  core::Image img = std::move(img_result.value());

  // Copy pixel data
  const size_t data_size = static_cast<size_t>(converted.rows) *
                          static_cast<size_t>(converted.cols) *
                          target_channels;
  std::memcpy(img.data(), converted.data, data_size);

  return core::Result<core::Image>(std::move(img));
}

core::Result<void> JpegAdapter::write(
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

  if (img.channels() != 1 && img.channels() != 3) {
    return core::Result<void>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "JPEG adapter supports only 1 or 3 channel images"
    ));
  }

  // Create cv::Mat from Image data
  const int cv_type = (img.channels() == 1) ? CV_8UC1 : CV_8UC3;
  cv::Mat cv_img(
      static_cast<int>(img.height()),
      static_cast<int>(img.width()),
      cv_type,
      const_cast<uint8_t*>(img.data()),
      static_cast<size_t>(img.stride())
  );

  // Convert RGB to BGR if needed (OpenCV expects BGR)
  cv::Mat to_write;
  if (img.channels() == 3) {
    cv::cvtColor(cv_img, to_write, cv::COLOR_RGB2BGR);
  } else {
    to_write = cv_img;
  }

  // Set JPEG quality parameter
  std::vector<int> params;
  params.push_back(cv::IMWRITE_JPEG_QUALITY);
  params.push_back(quality_);

  // Write JPEG file
  bool success = cv::imwrite(path, to_write, params);

  if (!success) {
    return core::Result<void>(core::Error(
        core::ErrorCode::kFileWriteError,
        "Failed to write JPEG: " + path
    ));
  }

  return core::Result<void>();
}

}  // namespace imagefilter::io
