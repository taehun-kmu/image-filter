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

#include "imagefilter/utils/tiling.hpp"

#include <algorithm>
#include <cmath>

namespace imagefilter::utils {

void calculate_tile_size(uint32_t image_width, uint32_t image_height,
                         uint32_t channels, size_t target_cache_size,
                         uint32_t& tile_width, uint32_t& tile_height) noexcept {
  // Calculate total bytes per pixel
  size_t bytes_per_pixel = channels;

  // If image fits entirely in cache, use full dimensions
  size_t image_size = image_width * image_height * bytes_per_pixel;
  if (image_size <= target_cache_size) {
    tile_width = image_width;
    tile_height = image_height;
    return;
  }

  // Calculate square tile size that fits in cache
  // Total pixels in tile = target_cache_size / bytes_per_pixel
  size_t max_pixels = target_cache_size / bytes_per_pixel;

  // Use square tiles for balanced cache access
  auto side_length = static_cast<uint32_t>(std::sqrt(static_cast<double>(max_pixels)));

  // Round down to power of 2 for better alignment
  // Find highest bit set
  uint32_t power_of_2 = 1;
  while (power_of_2 * 2 <= side_length) {
    power_of_2 *= 2;
  }

  // Use at least 32 pixels to amortize overhead
  side_length = std::max(power_of_2, 32u);

  // Clamp to image dimensions
  tile_width = std::min(side_length, image_width);
  tile_height = std::min(side_length, image_height);
}

TileIterator::TileIterator(uint32_t image_width, uint32_t image_height,
                           uint32_t channels, uint32_t tile_width,
                           uint32_t tile_height, int kernel_radius) noexcept
    : image_width_(image_width),
      image_height_(image_height),
      channels_(channels),
      tile_width_(std::min(tile_width, image_width)),
      tile_height_(std::min(tile_height, image_height)),
      kernel_radius_(kernel_radius) {}

TileIterator::Tile TileIterator::next() noexcept {
  Tile tile;
  tile.x = current_tile_x_;
  tile.y = current_tile_y_;
  tile.padding = static_cast<uint32_t>(kernel_radius_);

  // Calculate tile dimensions (may be smaller at boundaries)
  uint32_t remaining_width = image_width_ - current_tile_x_;
  uint32_t remaining_height = image_height_ - current_tile_y_;

  tile.width = std::min(tile_width_, remaining_width);
  tile.height = std::min(tile_height_, remaining_height);

  // Advance to next tile
  current_tile_x_ += tile_width_;

  if (current_tile_x_ >= image_width_) {
    // Move to next row
    current_tile_x_ = 0;
    current_tile_y_ += tile_height_;
  }

  return tile;
}

}  // namespace imagefilter::utils
