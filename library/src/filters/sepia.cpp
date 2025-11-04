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

#include "imagefilter/filters/sepia.hpp"

namespace imagefilter::filters {

uint8_t Sepia::clamp(int value) noexcept {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

void Sepia::apply_sepia(uint8_t r, uint8_t g, uint8_t b,
                        uint8_t& out_r, uint8_t& out_g, uint8_t& out_b) noexcept {
  // Sepia transformation matrix
  // R' = 0.393*R + 0.769*G + 0.189*B
  // G' = 0.349*R + 0.686*G + 0.168*B
  // B' = 0.272*R + 0.534*G + 0.131*B

  int new_r = static_cast<int>(0.393 * r + 0.769 * g + 0.189 * b);
  int new_g = static_cast<int>(0.349 * r + 0.686 * g + 0.168 * b);
  int new_b = static_cast<int>(0.272 * r + 0.534 * g + 0.131 * b);

  out_r = clamp(new_r);
  out_g = clamp(new_g);
  out_b = clamp(new_b);
}

core::Result<core::Image> Sepia::apply(const core::Image& input) const {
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

  // Create RGB output image (sepia is always RGB)
  auto output_result = core::Image::Create(width, height, 3);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  const uint8_t* input_data = input.data();
  uint8_t* output_data = output.data();

  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      uint8_t r, g, b;

      if (channels == 1) {
        // Grayscale: replicate gray value to all channels
        uint32_t in_offset = y * stride + x;
        r = g = b = input_data[in_offset];
      } else {
        // RGB: read channels
        uint32_t in_offset = y * stride + x * 3;
        r = input_data[in_offset + 0];
        g = input_data[in_offset + 1];
        b = input_data[in_offset + 2];
      }

      // Apply sepia transformation
      uint8_t out_r, out_g, out_b;
      apply_sepia(r, g, b, out_r, out_g, out_b);

      // Write output
      uint32_t out_offset = y * output.stride() + x * 3;
      output_data[out_offset + 0] = out_r;
      output_data[out_offset + 1] = out_g;
      output_data[out_offset + 2] = out_b;
    }
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
