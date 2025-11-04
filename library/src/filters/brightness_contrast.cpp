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

#include "imagefilter/filters/brightness_contrast.hpp"

#include <cmath>

namespace imagefilter::filters {

BrightnessContrast::BrightnessContrast(int brightness, int contrast) noexcept
    : brightness_(brightness), contrast_(contrast) {}

bool BrightnessContrast::is_valid_brightness() const noexcept {
  return brightness_ >= -100 && brightness_ <= 100;
}

bool BrightnessContrast::is_valid_contrast() const noexcept {
  return contrast_ >= -100 && contrast_ <= 100;
}

double BrightnessContrast::compute_alpha() const noexcept {
  // Convert contrast parameter [-100, 100] to alpha multiplier
  // contrast = 0 -> alpha = 1.0 (no change)
  // contrast > 0 -> alpha > 1.0 (increase contrast)
  // contrast < 0 -> alpha < 1.0 (decrease contrast)
  //
  // Formula: alpha = (contrast + 100) / 100
  // This gives: alpha in [0.0, 2.0] for contrast in [-100, 100]
  return (contrast_ + 100.0) / 100.0;
}

double BrightnessContrast::compute_beta() const noexcept {
  // Convert brightness parameter [-100, 100] to beta offset
  // brightness = 0 -> beta = 0 (no change)
  // brightness > 0 -> beta > 0 (increase brightness)
  // brightness < 0 -> beta < 0 (decrease brightness)
  //
  // Simple linear mapping: beta = brightness
  return static_cast<double>(brightness_);
}

uint8_t BrightnessContrast::clamp(int value) noexcept {
  if (value < 0) return 0;
  if (value > 255) return 255;
  return static_cast<uint8_t>(value);
}

core::Result<core::Image> BrightnessContrast::apply(const core::Image& input) const {
  // Validate parameters
  if (!is_valid_brightness()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Brightness must be in range [-100, 100]"));
  }

  if (!is_valid_contrast()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Contrast must be in range [-100, 100]"));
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

  const uint8_t* input_data = input.data();
  uint8_t* output_data = output.data();

  // Compute transformation parameters
  double alpha = compute_alpha();
  double beta = compute_beta();

  // Apply linear transformation: output = alpha * input + beta
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      for (uint32_t c = 0; c < channels; ++c) {
        uint32_t offset = y * stride + x * channels + c;

        // Read input pixel
        double pixel = static_cast<double>(input_data[offset]);

        // Apply transformation
        double result = alpha * pixel + beta;

        // Clamp and write output
        output_data[offset] = clamp(static_cast<int>(result));
      }
    }
  }

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
