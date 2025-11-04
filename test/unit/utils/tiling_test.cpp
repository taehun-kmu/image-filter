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

#include <catch2/catch_test_macros.hpp>

#include "imagefilter/utils/tiling.hpp"

using namespace imagefilter::utils;

TEST_CASE("calculate_tile_size", "[tiling]") {
  SECTION("Small image fits in cache") {
    uint32_t tile_w, tile_h;
    calculate_tile_size(100, 100, 3, 64 * 1024, tile_w, tile_h);

    // 100x100x3 = 30KB, fits in 64KB cache
    REQUIRE(tile_w == 100);
    REQUIRE(tile_h == 100);
  }

  SECTION("Large image requires tiling") {
    uint32_t tile_w, tile_h;
    calculate_tile_size(1920, 1080, 3, 64 * 1024, tile_w, tile_h);

    // Should tile to fit in cache
    REQUIRE(tile_w < 1920);
    REQUIRE(tile_h < 1080);

    // Verify tile fits in cache
    size_t tile_size = tile_w * tile_h * 3;
    REQUIRE(tile_size <= 64 * 1024);
  }

  SECTION("Tiles are square when possible") {
    uint32_t tile_w, tile_h;
    calculate_tile_size(2048, 2048, 3, 64 * 1024, tile_w, tile_h);

    // Should produce square tiles
    REQUIRE(tile_w == tile_h);
  }

  SECTION("Tiles are power of 2") {
    uint32_t tile_w, tile_h;
    calculate_tile_size(1000, 1000, 3, 64 * 1024, tile_w, tile_h);

    // Check if power of 2
    auto is_power_of_2 = [](uint32_t n) {
      return n > 0 && (n & (n - 1)) == 0;
    };

    REQUIRE(is_power_of_2(tile_w));
    REQUIRE(is_power_of_2(tile_h));
  }

  SECTION("Minimum tile size is respected") {
    uint32_t tile_w, tile_h;
    calculate_tile_size(4000, 4000, 3, 100, tile_w, tile_h);  // Very small cache

    // Should use at least 32x32 minimum
    REQUIRE(tile_w >= 32);
    REQUIRE(tile_h >= 32);
  }
}

TEST_CASE("TileIterator basic iteration", "[tiling]") {
  SECTION("Single tile for small image") {
    TileIterator iter(100, 100, 3, 128, 128);

    REQUIRE(iter.has_next());

    auto tile = iter.next();
    REQUIRE(tile.x == 0);
    REQUIRE(tile.y == 0);
    REQUIRE(tile.width == 100);
    REQUIRE(tile.height == 100);

    REQUIRE_FALSE(iter.has_next());
  }

  SECTION("Multiple tiles horizontally") {
    TileIterator iter(300, 100, 3, 100, 100);

    // Tile 0: [0, 0, 100, 100]
    REQUIRE(iter.has_next());
    auto tile0 = iter.next();
    REQUIRE(tile0.x == 0);
    REQUIRE(tile0.y == 0);
    REQUIRE(tile0.width == 100);
    REQUIRE(tile0.height == 100);

    // Tile 1: [100, 0, 100, 100]
    REQUIRE(iter.has_next());
    auto tile1 = iter.next();
    REQUIRE(tile1.x == 100);
    REQUIRE(tile1.y == 0);
    REQUIRE(tile1.width == 100);
    REQUIRE(tile1.height == 100);

    // Tile 2: [200, 0, 100, 100]
    REQUIRE(iter.has_next());
    auto tile2 = iter.next();
    REQUIRE(tile2.x == 200);
    REQUIRE(tile2.y == 0);
    REQUIRE(tile2.width == 100);
    REQUIRE(tile2.height == 100);

    REQUIRE_FALSE(iter.has_next());
  }

  SECTION("Multiple tiles vertically") {
    TileIterator iter(100, 300, 3, 100, 100);

    // Tile 0: [0, 0, 100, 100]
    auto tile0 = iter.next();
    REQUIRE(tile0.x == 0);
    REQUIRE(tile0.y == 0);

    // Tile 1: [0, 100, 100, 100]
    auto tile1 = iter.next();
    REQUIRE(tile1.x == 0);
    REQUIRE(tile1.y == 100);

    // Tile 2: [0, 200, 100, 100]
    auto tile2 = iter.next();
    REQUIRE(tile2.x == 0);
    REQUIRE(tile2.y == 200);

    REQUIRE_FALSE(iter.has_next());
  }

  SECTION("Grid of tiles") {
    TileIterator iter(200, 200, 3, 100, 100);

    // Should have 2x2 = 4 tiles
    int count = 0;
    while (iter.has_next()) {
      auto tile = iter.next();
      REQUIRE(tile.width <= 100);
      REQUIRE(tile.height <= 100);
      ++count;
    }

    REQUIRE(count == 4);
  }
}

TEST_CASE("TileIterator boundary handling", "[tiling]") {
  SECTION("Non-evenly divisible dimensions") {
    TileIterator iter(250, 150, 3, 100, 100);

    // Row 0: 3 tiles (100, 100, 50)
    auto tile0 = iter.next();
    REQUIRE(tile0.width == 100);

    auto tile1 = iter.next();
    REQUIRE(tile1.width == 100);

    auto tile2 = iter.next();
    REQUIRE(tile2.width == 50);  // Partial tile

    // Row 1: 3 tiles, height=50
    auto tile3 = iter.next();
    REQUIRE(tile3.height == 50);  // Partial height
    REQUIRE(tile3.width == 100);

    auto tile4 = iter.next();
    REQUIRE(tile4.height == 50);
    REQUIRE(tile4.width == 100);

    auto tile5 = iter.next();
    REQUIRE(tile5.height == 50);
    REQUIRE(tile5.width == 50);  // Partial both dimensions

    REQUIRE_FALSE(iter.has_next());
  }
}

TEST_CASE("TileIterator kernel padding", "[tiling]") {
  SECTION("Padding is set correctly") {
    int kernel_radius = 2;
    TileIterator iter(200, 200, 3, 100, 100, kernel_radius);

    auto tile = iter.next();
    REQUIRE(tile.padding == 2);
  }
}

TEST_CASE("TileIterator reset", "[tiling]") {
  SECTION("Reset allows re-iteration") {
    TileIterator iter(200, 100, 3, 100, 100);

    // First iteration
    auto tile1 = iter.next();
    auto tile2 = iter.next();
    REQUIRE_FALSE(iter.has_next());

    // Reset
    iter.reset();
    REQUIRE(iter.has_next());

    // Second iteration should produce same tiles
    auto tile1_again = iter.next();
    REQUIRE(tile1_again.x == tile1.x);
    REQUIRE(tile1_again.y == tile1.y);

    auto tile2_again = iter.next();
    REQUIRE(tile2_again.x == tile2.x);
    REQUIRE(tile2_again.y == tile2.y);
  }
}

TEST_CASE("TileIterator coverage", "[tiling]") {
  SECTION("All tiles cover entire image exactly once") {
    uint32_t image_w = 640;
    uint32_t image_h = 480;
    TileIterator iter(image_w, image_h, 3, 128, 128);

    std::vector<bool> covered(image_w * image_h, false);

    while (iter.has_next()) {
      auto tile = iter.next();

      // Mark all pixels in this tile as covered
      for (uint32_t y = tile.y; y < tile.y + tile.height; ++y) {
        for (uint32_t x = tile.x; x < tile.x + tile.width; ++x) {
          size_t idx = y * image_w + x;
          REQUIRE_FALSE(covered[idx]);  // No overlap
          covered[idx] = true;
        }
      }
    }

    // Verify all pixels covered
    for (bool pixel_covered : covered) {
      REQUIRE(pixel_covered);
    }
  }
}
