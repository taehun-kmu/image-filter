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

#include "imagefilter/filters/dilation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::filters {

Dilation::Dilation(int kernel_size, Shape shape) noexcept
    : kernel_size_(kernel_size), shape_(shape) {}

bool Dilation::is_valid_parameters() const noexcept {
  return kernel_size_ >= 3 && (kernel_size_ % 2) == 1;
}

void Dilation::generate_structuring_element(
    std::vector<std::pair<int, int>>& offsets) const noexcept {
  offsets.clear();

  const int radius = kernel_size_ / 2;

  switch (shape_) {
    case Shape::Rect:
      // Rectangular: all pixels in kernel_size x kernel_size box
      for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
          offsets.emplace_back(dx, dy);
        }
      }
      break;

    case Shape::Circle:
      // Circular: pixels within circle of radius kernel_size/2
      for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
          if (dx * dx + dy * dy <= radius * radius) {
            offsets.emplace_back(dx, dy);
          }
        }
      }
      break;

    case Shape::Cross:
      // Cross: horizontal and vertical lines through center
      // Horizontal line
      for (int dx = -radius; dx <= radius; ++dx) {
        offsets.emplace_back(dx, 0);
      }
      // Vertical line (excluding center which is already added)
      for (int dy = -radius; dy <= radius; ++dy) {
        if (dy != 0) {
          offsets.emplace_back(0, dy);
        }
      }
      break;
  }
}

void Dilation::apply_dilation_single_channel(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t stride,
    const std::vector<std::pair<int, int>>& offsets) const noexcept {
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      // Find maximum value in structuring element neighborhood
      uint8_t max_value = std::numeric_limits<uint8_t>::min();

      for (const auto& [dx, dy] : offsets) {
        // Compute neighbor coordinates with replicate padding
        int nx = static_cast<int>(x) + dx;
        int ny = static_cast<int>(y) + dy;

        // Clamp to image boundaries (replicate padding)
        nx = std::max(0, std::min(nx, static_cast<int>(width) - 1));
        ny = std::max(0, std::min(ny, static_cast<int>(height) - 1));

        const uint32_t offset = static_cast<uint32_t>(ny) * stride + static_cast<uint32_t>(nx);
        max_value = std::max(max_value, input[offset]);
      }

      output[y * stride + x] = max_value;
    }
  }
}

core::Result<core::Image> Dilation::apply(const core::Image& input) const {
  // Validate parameters
  if (!is_valid_parameters()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Dilation: kernel_size must be odd and >= 3"));
  }

  // Validate input image
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image is empty"));
  }

  const uint32_t width = input.width();
  const uint32_t height = input.height();
  const uint32_t channels = input.channels();

  // Generate structuring element
  std::vector<std::pair<int, int>> offsets;
  generate_structuring_element(offsets);

  // Create output image
  auto output_result = core::Image::Create(width, height, channels);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  // Apply dilation to each channel independently
  for (uint32_t c = 0; c < channels; ++c) {
    // Create temporary buffers for single channel processing
    std::vector<uint8_t> input_channel(width * height);
    std::vector<uint8_t> output_channel(width * height);

    // Extract channel
    for (uint32_t y = 0; y < height; ++y) {
      for (uint32_t x = 0; x < width; ++x) {
        const uint32_t offset = y * input.stride() + x * channels + c;
        input_channel[y * width + x] = input.data()[offset];
      }
    }

    // Apply dilation to this channel
    apply_dilation_single_channel(
        input_channel.data(),
        output_channel.data(),
        width,
        height,
        width,
        offsets);

    // Write back to output image
    for (uint32_t y = 0; y < height; ++y) {
      for (uint32_t x = 0; x < width; ++x) {
        const uint32_t offset = y * output.stride() + x * channels + c;
        output.data()[offset] = output_channel[y * width + x];
      }
    }
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
