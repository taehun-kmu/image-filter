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

#include "imagefilter/filters/box_blur.hpp"

#include "imagefilter/utils/simd.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::filters {

BoxBlur::BoxBlur(int kernel_size) noexcept : kernel_size_(kernel_size) {}

bool BoxBlur::is_valid_kernel_size() const noexcept {
  return kernel_size_ >= 3 && (kernel_size_ % 2) == 1;
}

core::Result<core::Image> BoxBlur::apply(const core::Image& input) const {
  // Validate kernel size
  if (!is_valid_kernel_size()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "BoxBlur kernel_size must be odd and >= 3"));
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

  // Create temporary buffer for intermediate horizontal pass
  auto temp_result = core::Image::Create(width, height, channels);
  if (!temp_result.has_value()) {
    return core::Result<core::Image>(temp_result.error());
  }
  core::Image temp = std::move(temp_result.value());

  // Apply separable blur: horizontal then vertical
  apply_horizontal_pass(input.data(), temp.data(), width, height, channels, stride);
  apply_vertical_pass(temp.data(), output.data(), width, height, channels, stride);

  return core::Result<core::Image>(std::move(output));
}

void BoxBlur::apply_horizontal_pass(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t channels,
    uint32_t stride) const noexcept {
  const float kernel_weight = 1.0f / static_cast<float>(kernel_size_);

  // Create box kernel (uniform weights)
  std::vector<float> kernel(kernel_size_, kernel_weight);

  // Process each row using SIMD-optimized convolution
  // Parallelize across rows (each row is independent)
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    const uint8_t* input_row = input + y * stride;
    uint8_t* output_row = output + y * stride;

    utils::simd_convolve_row(input_row, output_row, width, channels,
                             kernel.data(), kernel_size_);
  }
}

void BoxBlur::apply_vertical_pass(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t channels,
    uint32_t stride) const noexcept {
  const int radius = kernel_size_ / 2;
  const float kernel_weight = 1.0f / static_cast<float>(kernel_size_);

#ifdef __SSE2__
  // SIMD-optimized vertical pass
  // Parallelize across rows
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      for (uint32_t c = 0; c < channels; ++c) {
        float sum = 0.0f;

        // Accumulate vertical kernel
        for (int ky = -radius; ky <= radius; ++ky) {
          int sample_y = static_cast<int>(y) + ky;
          sample_y = std::max(0, std::min(sample_y, static_cast<int>(height) - 1));

          const uint32_t offset = sample_y * stride + x * channels + c;
          sum += static_cast<float>(input[offset]) * kernel_weight;
        }

        // Clamp and write output
        int result = static_cast<int>(sum + 0.5f);
        result = std::max(0, std::min(result, 255));

        const uint32_t out_offset = y * stride + x * channels + c;
        output[out_offset] = static_cast<uint8_t>(result);
      }
    }
  }
#else
  // Scalar fallback
  const int kernel_area = kernel_size_;

#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      for (uint32_t c = 0; c < channels; ++c) {
        int sum = 0;

        // Convolve with 1D vertical kernel
        for (int ky = -radius; ky <= radius; ++ky) {
          int sample_y = static_cast<int>(y) + ky;
          sample_y = std::max(0, std::min(sample_y, static_cast<int>(height) - 1));

          const uint32_t offset = sample_y * stride + x * channels + c;
          sum += input[offset];
        }

        // Average and write output
        const uint32_t out_offset = y * stride + x * channels + c;
        output[out_offset] = static_cast<uint8_t>(sum / kernel_area);
      }
    }
  }
#endif
}

}  // namespace imagefilter::filters
