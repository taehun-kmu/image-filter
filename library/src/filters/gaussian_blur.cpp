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

#include "imagefilter/filters/gaussian_blur.hpp"

#include "imagefilter/utils/simd.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::filters {

GaussianBlur::GaussianBlur(int kernel_size, double sigma) noexcept
    : kernel_size_(kernel_size), sigma_(sigma) {}

bool GaussianBlur::is_valid_parameters() const noexcept {
  return kernel_size_ >= 3 && (kernel_size_ % 2) == 1 && sigma_ > 0.0;
}

void GaussianBlur::generate_gaussian_kernel(float* kernel) const noexcept {
  const int radius = kernel_size_ / 2;
  const double two_sigma_squared = 2.0 * sigma_ * sigma_;
  const double normalization_factor = 1.0 / (sigma_ * std::sqrt(2.0 * M_PI));

  // Generate unnormalized Gaussian kernel
  double sum = 0.0;
  for (int i = 0; i < kernel_size_; ++i) {
    const int x = i - radius;
    const double exponent = -(x * x) / two_sigma_squared;
    kernel[i] = static_cast<float>(normalization_factor * std::exp(exponent));
    sum += kernel[i];
  }

  // Normalize kernel so that sum equals 1.0
  const float normalization = 1.0f / static_cast<float>(sum);
  for (int i = 0; i < kernel_size_; ++i) {
    kernel[i] *= normalization;
  }
}

core::Result<core::Image> GaussianBlur::apply(const core::Image& input) const {
  // Validate parameters
  if (!is_valid_parameters()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "GaussianBlur: kernel_size must be odd and >= 3, sigma must be > 0"));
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

  // Generate Gaussian kernel
  std::vector<float> kernel(kernel_size_);
  generate_gaussian_kernel(kernel.data());

  // Apply separable blur: horizontal then vertical
  apply_horizontal_pass(input.data(), temp.data(), width, height, channels,
                        stride, kernel.data());
  apply_vertical_pass(temp.data(), output.data(), width, height, channels,
                      stride, kernel.data());

  return core::Result<core::Image>(std::move(output));
}

void GaussianBlur::apply_horizontal_pass(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t channels,
    uint32_t stride,
    const float* kernel) const noexcept {
  // Process each row using SIMD-optimized convolution
  // Parallelize across rows (each row is independent)
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    const uint8_t* input_row = input + y * stride;
    uint8_t* output_row = output + y * stride;

    utils::simd_convolve_row(input_row, output_row, width, channels,
                             kernel, kernel_size_);
  }
}

void GaussianBlur::apply_vertical_pass(
    const uint8_t* input,
    uint8_t* output,
    uint32_t width,
    uint32_t height,
    uint32_t channels,
    uint32_t stride,
    const float* kernel) const noexcept {
  const int radius = kernel_size_ / 2;

  // Vertical pass with Gaussian kernel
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
          sum += static_cast<float>(input[offset]) * kernel[ky + radius];
        }

        // Clamp and write output
        int result = static_cast<int>(sum + 0.5f);
        result = std::max(0, std::min(result, 255));

        const uint32_t out_offset = y * stride + x * channels + c;
        output[out_offset] = static_cast<uint8_t>(result);
      }
    }
  }
}

}  // namespace imagefilter::filters
