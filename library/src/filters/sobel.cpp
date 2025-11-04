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

#include "imagefilter/filters/sobel.hpp"

#include "imagefilter/utils/simd.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::filters {

Sobel::Sobel(bool compute_direction) noexcept
    : compute_direction_(compute_direction) {}

void Sobel::convert_to_grayscale(
    const uint8_t* rgb,
    uint8_t* grayscale,
    uint32_t width,
    uint32_t height,
    uint32_t rgb_stride,
    uint32_t gray_stride) const noexcept {
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      const uint32_t rgb_offset = y * rgb_stride + x * 3;
      const uint8_t r = rgb[rgb_offset + 0];
      const uint8_t g = rgb[rgb_offset + 1];
      const uint8_t b = rgb[rgb_offset + 2];

      // ITU-R BT.601 luma coefficients
      const int gray = (77 * r + 150 * g + 29 * b) / 256;

      const uint32_t gray_offset = y * gray_stride + x;
      grayscale[gray_offset] = static_cast<uint8_t>(gray);
    }
  }
}

void Sobel::apply_sobel_gradients(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t stride,
    uint32_t output_stride,
    uint32_t output_channels) const noexcept {
  // Sobel kernels for Gx and Gy
  // Gx: [-1 0 1; -2 0 2; -1 0 1]
  // Gy: [-1 -2 -1; 0 0 0; 1 2 1]

#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      // Sample 3x3 neighborhood with replicate padding
      int samples[3][3];
      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          int sample_y = static_cast<int>(y) + dy;
          int sample_x = static_cast<int>(x) + dx;
          sample_y = std::max(0, std::min(sample_y, static_cast<int>(height) - 1));
          sample_x = std::max(0, std::min(sample_x, static_cast<int>(width) - 1));

          const uint32_t offset = sample_y * stride + sample_x;
          samples[dy + 1][dx + 1] = input[offset];
        }
      }

      // Compute Gx (horizontal gradient)
      int gx = -samples[0][0] + samples[0][2]
               - 2 * samples[1][0] + 2 * samples[1][2]
               - samples[2][0] + samples[2][2];

      // Compute Gy (vertical gradient)
      int gy = -samples[0][0] - 2 * samples[0][1] - samples[0][2]
               + samples[2][0] + 2 * samples[2][1] + samples[2][2];

      // Compute magnitude: sqrt(Gx� + Gy�)
      float magnitude = std::sqrt(static_cast<float>(gx * gx + gy * gy));
      magnitude = std::min(magnitude, 255.0f);

      const uint32_t out_offset = y * output_stride + x * output_channels;
      output[out_offset] = static_cast<uint8_t>(magnitude);
    }
  }
}

core::Result<core::Image> Sobel::apply(const core::Image& input) const {
  // Validate input image
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image is empty"));
  }

  const uint32_t width = input.width();
  const uint32_t height = input.height();
  const uint32_t channels = input.channels();

  // Output is always 1 channel (magnitude only)
  const uint32_t output_channels = 1;

  // Create output image
  auto output_result = core::Image::Create(width, height, output_channels);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  // If input is RGB, convert to grayscale first
  if (channels == 3) {
    // Create temporary grayscale image
    auto gray_result = core::Image::Create(width, height, 1);
    if (!gray_result.has_value()) {
      return core::Result<core::Image>(gray_result.error());
    }
    core::Image gray = std::move(gray_result.value());

    convert_to_grayscale(input.data(), gray.data(), width, height,
                         input.stride(), gray.stride());

    // Apply Sobel on grayscale
    apply_sobel_gradients(gray.data(), output.data(), width, height,
                          gray.stride(), output.stride(), output_channels);
  } else {
    // Input is already grayscale, apply Sobel directly
    apply_sobel_gradients(input.data(), output.data(), width, height,
                          input.stride(), output.stride(), output_channels);
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
