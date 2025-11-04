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

#include "imagefilter/io/color_converter.hpp"

#include <cstring>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

namespace imagefilter::io {

core::Result<core::Image> ColorConverter::rgbToBgr(const core::Image& input) {
  // Validate input
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image cannot be empty"
    ));
  }

  if (input.channels() != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input must be 3-channel RGB image"
    ));
  }

  // Create output image
  auto output_result = core::Image::Create(
      input.width(), input.height(), 3);

  if (!output_result.has_value()) {
    return output_result;
  }

  core::Image output = std::move(output_result.value());

  // Swap R and B channels
  for (uint32_t y = 0; y < input.height(); ++y) {
    for (uint32_t x = 0; x < input.width(); ++x) {
      const uint32_t idx = (y * input.width() + x) * 3;
      output.data()[idx + 0] = input.data()[idx + 2];  // R -> B
      output.data()[idx + 1] = input.data()[idx + 1];  // G -> G
      output.data()[idx + 2] = input.data()[idx + 0];  // B -> R
    }
  }

  return core::Result<core::Image>(std::move(output));
}

core::Result<core::Image> ColorConverter::bgrToRgb(const core::Image& input) {
  // RGB ↔ BGR conversion is symmetric
  return rgbToBgr(input);
}

core::Result<core::Image> ColorConverter::rgbToGrayscale(
    const core::Image& input) {
  // Validate input
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image cannot be empty"
    ));
  }

  if (input.channels() != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input must be 3-channel RGB image"
    ));
  }

  // Create output image
  auto output_result = core::Image::Create(
      input.width(), input.height(), 1);

  if (!output_result.has_value()) {
    return output_result;
  }

  core::Image output = std::move(output_result.value());

  // Apply weighted grayscale formula: 0.299*R + 0.587*G + 0.114*B
  for (uint32_t y = 0; y < input.height(); ++y) {
    for (uint32_t x = 0; x < input.width(); ++x) {
      const uint32_t rgb_idx = (y * input.width() + x) * 3;
      const uint32_t gray_idx = y * input.width() + x;

      const float r = static_cast<float>(input.data()[rgb_idx + 0]);
      const float g = static_cast<float>(input.data()[rgb_idx + 1]);
      const float b = static_cast<float>(input.data()[rgb_idx + 2]);

      const float gray = 0.299f * r + 0.587f * g + 0.114f * b;

      output.data()[gray_idx] = static_cast<uint8_t>(gray + 0.5f);
    }
  }

  return core::Result<core::Image>(std::move(output));
}

core::Result<core::Image> ColorConverter::grayscaleToRgb(
    const core::Image& input) {
  // Validate input
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image cannot be empty"
    ));
  }

  if (input.channels() != 1) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input must be 1-channel grayscale image"
    ));
  }

  // Create output image
  auto output_result = core::Image::Create(
      input.width(), input.height(), 3);

  if (!output_result.has_value()) {
    return output_result;
  }

  core::Image output = std::move(output_result.value());

  // Replicate grayscale value to all RGB channels
  for (uint32_t y = 0; y < input.height(); ++y) {
    for (uint32_t x = 0; x < input.width(); ++x) {
      const uint32_t gray_idx = y * input.width() + x;
      const uint32_t rgb_idx = (y * input.width() + x) * 3;

      const uint8_t gray = input.data()[gray_idx];
      output.data()[rgb_idx + 0] = gray;  // R
      output.data()[rgb_idx + 1] = gray;  // G
      output.data()[rgb_idx + 2] = gray;  // B
    }
  }

  return core::Result<core::Image>(std::move(output));
}

core::Result<core::Image> ColorConverter::rgbToHsv(const core::Image& input) {
  // Validate input
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image cannot be empty"
    ));
  }

  if (input.channels() != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input must be 3-channel RGB image"
    ));
  }

  // Create cv::Mat from input (RGB)
  cv::Mat rgb_mat(
      static_cast<int>(input.height()),
      static_cast<int>(input.width()),
      CV_8UC3,
      const_cast<uint8_t*>(input.data()),
      static_cast<size_t>(input.stride())
  );

  // Convert RGB to HSV using OpenCV
  cv::Mat hsv_mat;
  cv::cvtColor(rgb_mat, hsv_mat, cv::COLOR_RGB2HSV);

  // Ensure continuous memory layout
  if (!hsv_mat.isContinuous()) {
    hsv_mat = hsv_mat.clone();
  }

  // Create output image
  auto output_result = core::Image::Create(
      input.width(), input.height(), 3);

  if (!output_result.has_value()) {
    return output_result;
  }

  core::Image output = std::move(output_result.value());

  // Copy HSV data
  const size_t data_size = static_cast<size_t>(hsv_mat.rows) *
                          static_cast<size_t>(hsv_mat.cols) * 3;
  std::memcpy(output.data(), hsv_mat.data, data_size);

  return core::Result<core::Image>(std::move(output));
}

core::Result<core::Image> ColorConverter::hsvToRgb(const core::Image& input) {
  // Validate input
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image cannot be empty"
    ));
  }

  if (input.channels() != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input must be 3-channel HSV image"
    ));
  }

  // Create cv::Mat from input (HSV)
  cv::Mat hsv_mat(
      static_cast<int>(input.height()),
      static_cast<int>(input.width()),
      CV_8UC3,
      const_cast<uint8_t*>(input.data()),
      static_cast<size_t>(input.stride())
  );

  // Convert HSV to RGB using OpenCV
  cv::Mat rgb_mat;
  cv::cvtColor(hsv_mat, rgb_mat, cv::COLOR_HSV2RGB);

  // Ensure continuous memory layout
  if (!rgb_mat.isContinuous()) {
    rgb_mat = rgb_mat.clone();
  }

  // Create output image
  auto output_result = core::Image::Create(
      input.width(), input.height(), 3);

  if (!output_result.has_value()) {
    return output_result;
  }

  core::Image output = std::move(output_result.value());

  // Copy RGB data
  const size_t data_size = static_cast<size_t>(rgb_mat.rows) *
                          static_cast<size_t>(rgb_mat.cols) * 3;
  std::memcpy(output.data(), rgb_mat.data, data_size);

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::io
