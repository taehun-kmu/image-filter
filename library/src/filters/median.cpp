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

#include "imagefilter/filters/median.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::filters {

Median::Median(int window_size) noexcept : window_size_(window_size) {}

bool Median::is_valid_window_size() const noexcept {
  return window_size_ >= 3 && (window_size_ % 2) == 1;
}

uint8_t Median::find_median_from_histogram(
    const int* histogram,
    int window_area) noexcept {
  const int median_position = window_area / 2;
  int count = 0;

  for (int value = 0; value < 256; ++value) {
    count += histogram[value];
    if (count > median_position) {
      return static_cast<uint8_t>(value);
    }
  }

  return 255;  // Fallback (should never reach here with valid input)
}

core::Result<core::Image> Median::apply(const core::Image& input) const {
  // Validate window size
  if (!is_valid_window_size()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Median window_size must be odd and >= 3"));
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
  const uint32_t stride = input.stride();

  // Create output image
  auto output_result = core::Image::Create(width, height, channels);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  // Process each channel independently
  for (uint32_t c = 0; c < channels; ++c) {
    apply_median_channel(input.data(), output.data(), width, height,
                         channels, stride, c);
  }

  return core::Result<core::Image>(std::move(output));
}

void Median::apply_median_channel(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t channels,
    uint32_t stride,
    uint32_t channel) const noexcept {
  const int radius = window_size_ / 2;
  const int window_area = window_size_ * window_size_;

  // Process each pixel
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    // Each thread needs its own histogram
    std::array<int, 256> histogram{};

    for (uint32_t x = 0; x < width; ++x) {
      // Clear histogram for new window
      histogram.fill(0);

      // Build histogram for current window
      for (int wy = -radius; wy <= radius; ++wy) {
        int sample_y = static_cast<int>(y) + wy;
        sample_y = std::max(0, std::min(sample_y, static_cast<int>(height) - 1));

        for (int wx = -radius; wx <= radius; ++wx) {
          int sample_x = static_cast<int>(x) + wx;
          sample_x = std::max(0, std::min(sample_x, static_cast<int>(width) - 1));

          const uint32_t offset = sample_y * stride + sample_x * channels + channel;
          ++histogram[input[offset]];
        }
      }

      // Find median from histogram
      uint8_t median_value = find_median_from_histogram(histogram.data(), window_area);

      // Write output
      const uint32_t out_offset = y * stride + x * channels + channel;
      output[out_offset] = median_value;
    }
  }
}

}  // namespace imagefilter::filters
