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

#include "imagefilter/filters/edge_detection.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace imagefilter::filters {

EdgeDetection::EdgeDetection(uint8_t threshold) noexcept
    : threshold_(threshold) {}

uint8_t EdgeDetection::to_grayscale(uint8_t r, uint8_t g, uint8_t b) noexcept {
  // ITU-R BT.601 standard weights
  return static_cast<uint8_t>(0.299 * r + 0.587 * g + 0.114 * b);
}

uint8_t EdgeDetection::compute_edge(int gx, int gy) const noexcept {
  // Compute gradient magnitude: sqrt(gx² + gy²)
  double magnitude = std::sqrt(static_cast<double>(gx * gx + gy * gy));

  // Apply threshold to produce binary edge map
  return (magnitude >= threshold_) ? 255 : 0;
}

core::Result<core::Image> EdgeDetection::apply(const core::Image& input) const {
  // Validate input image
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image is empty"));
  }

  const uint32_t width = input.width();
  const uint32_t height = input.height();
  const uint32_t channels = input.channels();
  const uint32_t stride = input.stride();

  // Create grayscale working image
  auto gray_result = core::Image::Create(width, height, 1);
  if (!gray_result.has_value()) {
    return core::Result<core::Image>(gray_result.error());
  }
  core::Image gray = std::move(gray_result.value());

  // Convert to grayscale if needed
  const uint8_t* input_data = input.data();
  uint8_t* gray_data = gray.data();

  if (channels == 1) {
    // Already grayscale, copy data
    std::memcpy(gray_data, input_data, input.size());
  } else if (channels == 3) {
    // Convert RGB to grayscale
    for (uint32_t y = 0; y < height; ++y) {
      for (uint32_t x = 0; x < width; ++x) {
        uint32_t in_offset = y * stride + x * 3;
        uint32_t out_offset = y * gray.stride() + x;

        uint8_t r = input_data[in_offset + 0];
        uint8_t g = input_data[in_offset + 1];
        uint8_t b = input_data[in_offset + 2];

        gray_data[out_offset] = to_grayscale(r, g, b);
      }
    }
  } else {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Unsupported number of channels"));
  }

  // Create output image for edge map
  auto output_result = core::Image::Create(width, height, 1);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());
  uint8_t* output_data = output.data();

  // Sobel kernels:
  // Gx (horizontal):     Gy (vertical):
  //   [-1  0  1]           [-1 -2 -1]
  //   [-2  0  2]           [ 0  0  0]
  //   [-1  0  1]           [ 1  2  1]

  // Apply Sobel operator
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      // Get 3x3 neighborhood with replicate padding
      int cy = static_cast<int>(y);
      int cx = static_cast<int>(x);

      int top_y = std::max(0, cy - 1);
      int bottom_y = std::min(static_cast<int>(height) - 1, cy + 1);
      int left_x = std::max(0, cx - 1);
      int right_x = std::min(static_cast<int>(width) - 1, cx + 1);

      // Read 3x3 neighborhood
      int p00 = gray_data[top_y * gray.stride() + left_x];
      int p01 = gray_data[top_y * gray.stride() + cx];
      int p02 = gray_data[top_y * gray.stride() + right_x];

      int p10 = gray_data[cy * gray.stride() + left_x];
      int p12 = gray_data[cy * gray.stride() + right_x];

      int p20 = gray_data[bottom_y * gray.stride() + left_x];
      int p21 = gray_data[bottom_y * gray.stride() + cx];
      int p22 = gray_data[bottom_y * gray.stride() + right_x];

      // Compute gradients
      // Gx = [-1  0  1] * [p00 p01 p02]
      //      [-2  0  2]   [p10 p11 p12]
      //      [-1  0  1]   [p20 p21 p22]
      int gx = -p00 + p02 - 2*p10 + 2*p12 - p20 + p22;

      // Gy = [-1 -2 -1] * [p00 p01 p02]
      //      [ 0  0  0]   [p10 p11 p12]
      //      [ 1  2  1]   [p20 p21 p22]
      int gy = -p00 - 2*p01 - p02 + p20 + 2*p21 + p22;

      // Compute edge value
      output_data[y * output.stride() + x] = compute_edge(gx, gy);
    }
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
