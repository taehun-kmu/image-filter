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

#include "imagefilter/filters/sharpen.hpp"

#include <algorithm>

namespace imagefilter::filters {

Sharpen::Sharpen(double strength) noexcept : strength_(strength) {}

uint8_t Sharpen::clamp(int value) noexcept {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

core::Result<core::Image> Sharpen::apply(const core::Image& input) const {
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

  // Create output image
  auto output_result = core::Image::Create(width, height, channels);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  const uint8_t* input_data = input.data();
  uint8_t* output_data = output.data();

  // Laplacian sharpening kernel:
  //   [ 0, -1,  0]
  //   [-1,  5, -1]
  //   [ 0, -1,  0]
  //
  // Apply convolution for each pixel
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      for (uint32_t c = 0; c < channels; ++c) {
        // Current pixel
        int center_y = static_cast<int>(y);
        int center_x = static_cast<int>(x);

        // Get neighbor coordinates with replicate padding
        int top_y = std::max(0, center_y - 1);
        int bottom_y = std::min(static_cast<int>(height) - 1, center_y + 1);
        int left_x = std::max(0, center_x - 1);
        int right_x = std::min(static_cast<int>(width) - 1, center_x + 1);

        // Read pixel values
        int center = input_data[center_y * stride + center_x * channels + c];
        int top = input_data[top_y * stride + center_x * channels + c];
        int bottom = input_data[bottom_y * stride + center_x * channels + c];
        int left = input_data[center_y * stride + left_x * channels + c];
        int right = input_data[center_y * stride + right_x * channels + c];

        // Apply Laplacian kernel: 5*center - top - bottom - left - right
        // Then scale by strength
        double result = strength_ * (5.0 * center - top - bottom - left - right);

        // Clamp to [0, 255]
        output_data[y * stride + x * channels + c] = clamp(static_cast<int>(result));
      }
    }
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
