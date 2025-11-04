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
#include <catch2/benchmark/catch_benchmark.hpp>

#include "imagefilter/utils/memory_pool.hpp"
#include <cstdlib>
#include <vector>

using namespace imagefilter::utils;

TEST_CASE("MemoryPool Performance Benchmarks", "[memory_pool][benchmark][!benchmark]") {
  SECTION("Pool allocation vs malloc") {
    constexpr size_t buffer_size = 1024 * 1024;  // 1MB

    BENCHMARK("MemoryPool allocate/release") {
      auto& pool = MemoryPool::instance();
      void* buffer = pool.allocate(buffer_size);
      pool.release(buffer);
      return buffer;
    };

    BENCHMARK("malloc/free") {
      void* buffer = std::malloc(buffer_size);
      std::free(buffer);
      return buffer;
    };
  }

  SECTION("Reuse performance") {
    auto& pool = MemoryPool::instance();
    constexpr size_t buffer_size = 512 * 1024;  // 512KB

    // Pre-allocate and release to populate free list
    void* warmup = pool.allocate(buffer_size);
    pool.release(warmup);

    BENCHMARK("MemoryPool reuse (from free list)") {
      void* buffer = pool.allocate(buffer_size);
      pool.release(buffer);
      return buffer;
    };
  }

  SECTION("Multiple allocation patterns") {
    auto& pool = MemoryPool::instance();

    BENCHMARK("Batch allocate/release 100x 64KB") {
      std::vector<void*> buffers;
      buffers.reserve(100);

      for (int i = 0; i < 100; ++i) {
        buffers.push_back(pool.allocate(64 * 1024));
      }

      for (void* buffer : buffers) {
        pool.release(buffer);
      }

      return buffers.size();
    };
  }

  SECTION("Mixed size allocations") {
    auto& pool = MemoryPool::instance();

    BENCHMARK("Mixed sizes (4KB, 64KB, 1MB)") {
      void* small = pool.allocate(4 * 1024);
      void* medium = pool.allocate(64 * 1024);
      void* large = pool.allocate(1024 * 1024);

      pool.release(small);
      pool.release(medium);
      pool.release(large);

      return large;
    };
  }
}
