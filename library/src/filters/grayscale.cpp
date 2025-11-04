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

#include "imagefilter/filters/grayscale.hpp"

#include <cstring>

namespace imagefilter::filters {

uint8_t Grayscale::to_grayscale(uint8_t r, uint8_t g, uint8_t b) noexcept {
  // ITU-R BT.601 standard luminance weights
  return static_cast<uint8_t>(0.299 * r + 0.587 * g + 0.114 * b);
}

core::Result<core::Image> Grayscale::apply(const core::Image& input) const {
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

  // Validate channel count
  if (channels != 1 && channels != 3) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Unsupported number of channels (must be 1 or 3)"));
  }

  // Create grayscale output image
  auto output_result = core::Image::Create(width, height, 1);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  const uint8_t* input_data = input.data();
  uint8_t* output_data = output.data();

  if (channels == 1) {
    // Already grayscale, copy data
    std::memcpy(output_data, input_data, input.size());
  } else {
    // Convert RGB to grayscale
    for (uint32_t y = 0; y < height; ++y) {
      for (uint32_t x = 0; x < width; ++x) {
        uint32_t in_offset = y * stride + x * 3;
        uint32_t out_offset = y * output.stride() + x;

        uint8_t r = input_data[in_offset + 0];
        uint8_t g = input_data[in_offset + 1];
        uint8_t b = input_data[in_offset + 2];

        output_data[out_offset] = to_grayscale(r, g, b);
      }
    }
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
