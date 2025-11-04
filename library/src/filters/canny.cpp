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

#include "imagefilter/filters/canny.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <queue>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::filters {

Canny::Canny(double low_threshold, double high_threshold) noexcept
    : low_threshold_(low_threshold), high_threshold_(high_threshold) {}

core::Result<core::Image> Canny::apply_gaussian_blur(const core::Image& input) const {
  // Use Gaussian blur with kernel size 5 and sigma 1.0 for noise reduction
  GaussianBlur blur(5, 1.0);
  return blur.apply(input);
}

void Canny::compute_gradients(
    const uint8_t* input,
    float* magnitude,
    float* direction,
    uint32_t width,
    uint32_t height,
    uint32_t stride) const noexcept {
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

          const uint32_t offset = static_cast<uint32_t>(sample_y) * stride + static_cast<uint32_t>(sample_x);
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

      // Compute magnitude: sqrt(Gx² + Gy²)
      const uint32_t idx = y * width + x;
      magnitude[idx] = std::sqrt(static_cast<float>(gx * gx + gy * gy));

      // Compute direction: atan2(Gy, Gx)
      direction[idx] = std::atan2(static_cast<float>(gy), static_cast<float>(gx));
    }
  }
}

void Canny::non_maximum_suppression(
    const float* magnitude,
    const float* direction,
    float* suppressed,
    uint32_t width,
    uint32_t height) const noexcept {
  // Initialize suppressed to zero
  std::memset(suppressed, 0, width * height * sizeof(float));

#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 1; y < height - 1; ++y) {
    for (uint32_t x = 1; x < width - 1; ++x) {
      const uint32_t idx = y * width + x;
      const float mag = magnitude[idx];
      const float angle = direction[idx];

      // Convert angle to [0, 180) degrees
      float angle_deg = angle * 180.0f / static_cast<float>(M_PI);
      if (angle_deg < 0.0f) {
        angle_deg += 180.0f;
      }

      // Quantize direction to one of 4 sectors (0°, 45°, 90°, 135°)
      // Sector 0: 0° (horizontal edge, vertical gradient)
      // Sector 1: 45° (diagonal edge)
      // Sector 2: 90° (vertical edge, horizontal gradient)
      // Sector 3: 135° (diagonal edge)

      float neighbor1 = 0.0f;
      float neighbor2 = 0.0f;

      if ((angle_deg >= 0.0f && angle_deg < 22.5f) || (angle_deg >= 157.5f && angle_deg < 180.0f)) {
        // Sector 0: Compare with left and right neighbors
        neighbor1 = magnitude[idx - 1];
        neighbor2 = magnitude[idx + 1];
      } else if (angle_deg >= 22.5f && angle_deg < 67.5f) {
        // Sector 1: Compare with diagonal neighbors (top-right and bottom-left)
        neighbor1 = magnitude[(y - 1) * width + (x + 1)];
        neighbor2 = magnitude[(y + 1) * width + (x - 1)];
      } else if (angle_deg >= 67.5f && angle_deg < 112.5f) {
        // Sector 2: Compare with top and bottom neighbors
        neighbor1 = magnitude[(y - 1) * width + x];
        neighbor2 = magnitude[(y + 1) * width + x];
      } else {
        // Sector 3: Compare with diagonal neighbors (top-left and bottom-right)
        neighbor1 = magnitude[(y - 1) * width + (x - 1)];
        neighbor2 = magnitude[(y + 1) * width + (x + 1)];
      }

      // Keep pixel only if it's a local maximum along gradient direction
      if (mag >= neighbor1 && mag >= neighbor2) {
        suppressed[idx] = mag;
      }
    }
  }
}

void Canny::double_threshold(
    const float* suppressed,
    uint8_t* edges,
    uint32_t width,
    uint32_t height) const noexcept {
  // Classify pixels: strong (255), weak (128), or none (0)
  const float low = static_cast<float>(low_threshold_);
  const float high = static_cast<float>(high_threshold_);

#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      const uint32_t idx = y * width + x;
      const float mag = suppressed[idx];

      if (mag >= high) {
        edges[idx] = 255;  // Strong edge
      } else if (mag >= low) {
        edges[idx] = 128;  // Weak edge
      } else {
        edges[idx] = 0;    // Not an edge
      }
    }
  }
}

void Canny::edge_tracking_by_hysteresis(
    uint8_t* edges,
    uint32_t width,
    uint32_t height) const noexcept {
  // BFS to trace weak edges connected to strong edges
  std::queue<std::pair<uint32_t, uint32_t>> queue;

  // Find all strong edge pixels and add them to queue
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      const uint32_t idx = y * width + x;
      if (edges[idx] == 255) {
        queue.push({x, y});
      }
    }
  }

  // 8-connected neighborhood offsets
  const int dx[] = {-1, 0, 1, -1, 1, -1, 0, 1};
  const int dy[] = {-1, -1, -1, 0, 0, 1, 1, 1};

  // BFS to connect weak edges to strong edges
  while (!queue.empty()) {
    const auto [x, y] = queue.front();
    queue.pop();

    // Check 8-connected neighbors
    for (int i = 0; i < 8; ++i) {
      const int nx = static_cast<int>(x) + dx[i];
      const int ny = static_cast<int>(y) + dy[i];

      // Check bounds
      if (nx >= 0 && nx < static_cast<int>(width) &&
          ny >= 0 && ny < static_cast<int>(height)) {
        const uint32_t nidx = static_cast<uint32_t>(ny) * width + static_cast<uint32_t>(nx);

        // If neighbor is weak edge, promote it to strong edge
        if (edges[nidx] == 128) {
          edges[nidx] = 255;
          queue.push({static_cast<uint32_t>(nx), static_cast<uint32_t>(ny)});
        }
      }
    }
  }

  // Suppress remaining weak edges (not connected to strong edges)
#ifdef _OPENMP
  #pragma omp parallel for schedule(static)
#endif
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      const uint32_t idx = y * width + x;
      if (edges[idx] == 128) {
        edges[idx] = 0;
      }
    }
  }
}

core::Result<core::Image> Canny::apply(const core::Image& input) const {
  // Validate input image
  if (input.empty()) {
    return core::Result<core::Image>(core::Error(
        core::ErrorCode::kInvalidArgument,
        "Input image is empty"));
  }

  const uint32_t width = input.width();
  const uint32_t height = input.height();

  // Stage 1: Apply Gaussian blur for noise reduction
  auto blurred_result = apply_gaussian_blur(input);
  if (!blurred_result.has_value()) {
    return core::Result<core::Image>(blurred_result.error());
  }
  core::Image blurred = std::move(blurred_result.value());

  // Convert to grayscale if needed
  const uint8_t* gray_data = blurred.data();
  uint32_t gray_stride = blurred.stride();
  std::unique_ptr<uint8_t[]> gray_buffer;

  if (blurred.channels() == 3) {
    // Create temporary grayscale buffer
    gray_buffer = std::make_unique<uint8_t[]>(width * height);

    // Convert RGB to grayscale using ITU-R BT.601 luma coefficients
    for (uint32_t y = 0; y < height; ++y) {
      for (uint32_t x = 0; x < width; ++x) {
        const uint32_t rgb_offset = y * blurred.stride() + x * 3;
        const uint8_t r = blurred.data()[rgb_offset + 0];
        const uint8_t g = blurred.data()[rgb_offset + 1];
        const uint8_t b = blurred.data()[rgb_offset + 2];

        const int gray = (77 * r + 150 * g + 29 * b) / 256;
        gray_buffer[y * width + x] = static_cast<uint8_t>(gray);
      }
    }

    gray_data = gray_buffer.get();
    gray_stride = width;
  }

  // Stage 2: Compute Sobel gradients (magnitude and direction)
  std::vector<float> magnitude(width * height);
  std::vector<float> direction(width * height);
  compute_gradients(gray_data, magnitude.data(), direction.data(),
                    width, height, gray_stride);

  // Stage 3: Non-maximum suppression
  std::vector<float> suppressed(width * height);
  non_maximum_suppression(magnitude.data(), direction.data(),
                          suppressed.data(), width, height);

  // Create output image for edge map
  auto output_result = core::Image::Create(width, height, 1);
  if (!output_result.has_value()) {
    return core::Result<core::Image>(output_result.error());
  }
  core::Image output = std::move(output_result.value());

  // Stage 4: Double thresholding
  double_threshold(suppressed.data(), output.data(), width, height);

  // Stage 5: Edge tracking by hysteresis
  edge_tracking_by_hysteresis(output.data(), width, height);

  return core::Result<core::Image>(std::move(output));
}

}  // namespace imagefilter::filters
