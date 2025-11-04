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

#ifndef IMAGEFILTER__UTILS__TILING_HPP_
#define IMAGEFILTER__UTILS__TILING_HPP_

#include <cstddef>
#include <cstdint>

namespace imagefilter::utils {

/**
 * @brief Cache-aware image tiling utilities.
 *
 * Provides utilities for processing images in cache-friendly tiles to
 * optimize memory access patterns and reduce cache misses.
 *
 * Typical L2 cache sizes:
 * - Modern CPUs: 256KB - 512KB per core
 * - Tile size: 64KB (fits comfortably in L1) to 256KB (fits in L2)
 *
 * For a 3-channel RGB image, a 128x128 tile = 128 * 128 * 3 = 49KB
 * which fits well in L1 cache (typically 32-64KB).
 */

/**
 * @brief Calculate optimal tile size for image processing.
 *
 * Determines tile dimensions that fit well in CPU cache while being
 * large enough to amortize overhead.
 *
 * @param image_width Image width in pixels.
 * @param image_height Image height in pixels.
 * @param channels Number of channels per pixel.
 * @param target_cache_size Target cache size in bytes (default: 64KB for L1).
 * @param tile_width Output: calculated tile width.
 * @param tile_height Output: calculated tile height.
 *
 * @note Returned tile dimensions are always <= image dimensions.
 * @note For small images, returns full image dimensions.
 */
void calculate_tile_size(uint32_t image_width, uint32_t image_height,
                         uint32_t channels, size_t target_cache_size,
                         uint32_t& tile_width, uint32_t& tile_height) noexcept;

/**
 * @brief Iterator for processing image tiles.
 *
 * Provides iteration over image tiles with proper boundary handling.
 * Tiles are processed row-major (left-to-right, top-to-bottom).
 *
 * Example usage:
 * @code
 * TileIterator iter(1920, 1080, 3, 128, 128);
 * while (iter.has_next()) {
 *   auto tile = iter.next();
 *   // Process tile: image region [tile.x, tile.y, tile.width, tile.height]
 *   process_tile(tile.x, tile.y, tile.width, tile.height);
 * }
 * @endcode
 */
class TileIterator {
 public:
  /**
   * @brief Tile region descriptor.
   */
  struct Tile {
    uint32_t x;       ///< Tile origin X coordinate
    uint32_t y;       ///< Tile origin Y coordinate
    uint32_t width;   ///< Tile width (may be less than tile_width at boundaries)
    uint32_t height;  ///< Tile height (may be less than tile_height at boundaries)
    uint32_t padding; ///< Padding for kernel overlap (in pixels)
  };

  /**
   * @brief Construct tile iterator.
   *
   * @param image_width Total image width.
   * @param image_height Total image height.
   * @param channels Number of channels.
   * @param tile_width Tile width (will be clamped to image_width).
   * @param tile_height Tile height (will be clamped to image_height).
   * @param kernel_radius Convolution kernel radius for padding (default 0).
   */
  TileIterator(uint32_t image_width, uint32_t image_height, uint32_t channels,
               uint32_t tile_width, uint32_t tile_height,
               int kernel_radius = 0) noexcept;

  /**
   * @brief Check if more tiles remain.
   * @return True if next() can be called.
   */
  bool has_next() const noexcept { return current_tile_y_ < image_height_; }

  /**
   * @brief Get next tile.
   * @return Tile descriptor.
   * @warning Calling when has_next() is false is undefined behavior.
   */
  Tile next() noexcept;

  /**
   * @brief Reset iterator to beginning.
   */
  void reset() noexcept {
    current_tile_x_ = 0;
    current_tile_y_ = 0;
  }

 private:
  uint32_t image_width_;
  uint32_t image_height_;
  uint32_t channels_;
  uint32_t tile_width_;
  uint32_t tile_height_;
  int kernel_radius_;

  uint32_t current_tile_x_ = 0;
  uint32_t current_tile_y_ = 0;
};

}  // namespace imagefilter::utils

#endif  // IMAGEFILTER__UTILS__TILING_HPP_
