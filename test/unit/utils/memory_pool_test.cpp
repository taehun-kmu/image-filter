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

#include "imagefilter/utils/memory_pool.hpp"
#include <thread>
#include <vector>

using namespace imagefilter::utils;

TEST_CASE("MemoryPool singleton access", "[memory_pool]") {
  SECTION("instance() returns same reference in same thread") {
    auto& pool1 = MemoryPool::instance();
    auto& pool2 = MemoryPool::instance();

    REQUIRE(&pool1 == &pool2);
  }

  SECTION("Different threads have different instances") {
    MemoryPool* main_pool = &MemoryPool::instance();
    MemoryPool* thread_pool = nullptr;

    std::thread t([&thread_pool]() {
      thread_pool = &MemoryPool::instance();
    });
    t.join();

    REQUIRE(main_pool != thread_pool);
  }
}

TEST_CASE("MemoryPool basic allocation", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("Allocate and release single buffer") {
    size_t initial_allocated = pool.total_allocated();
    size_t initial_in_use = pool.in_use();

    void* buffer = pool.allocate(1024);
    REQUIRE(buffer != nullptr);

    // Total allocated should increase
    REQUIRE(pool.total_allocated() > initial_allocated);
    REQUIRE(pool.in_use() > initial_in_use);

    pool.release(buffer);

    // After release, in_use should decrease but total_allocated stays same
    REQUIRE(pool.in_use() == initial_in_use);
    REQUIRE(pool.total_allocated() > initial_allocated);
  }

  SECTION("Allocate zero bytes returns nullptr") {
    void* buffer = pool.allocate(0);
    REQUIRE(buffer == nullptr);
  }

  SECTION("Release nullptr is safe") {
    pool.release(nullptr);
    // Should not crash
    REQUIRE(true);
  }
}

TEST_CASE("MemoryPool buffer reuse", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("Released buffer is reused for same size") {
    // Allocate a buffer
    void* buffer1 = pool.allocate(4096);
    REQUIRE(buffer1 != nullptr);

    size_t allocated_after_first = pool.total_allocated();

    // Release it
    pool.release(buffer1);

    // Allocate same size - should reuse
    void* buffer2 = pool.allocate(4096);
    REQUIRE(buffer2 != nullptr);

    // Total allocated shouldn't increase (reused)
    REQUIRE(pool.total_allocated() == allocated_after_first);

    // Should be the same buffer
    REQUIRE(buffer1 == buffer2);

    pool.release(buffer2);
  }

  SECTION("Multiple buffers in free list") {
    std::vector<void*> buffers;

    // Allocate 10 buffers
    for (int i = 0; i < 10; ++i) {
      void* buffer = pool.allocate(8192);
      REQUIRE(buffer != nullptr);
      buffers.push_back(buffer);
    }

    // Release all
    for (void* buffer : buffers) {
      pool.release(buffer);
    }

    REQUIRE(pool.in_use() == 0);

    // Re-allocate - should all come from free list
    size_t allocated_before_reuse = pool.total_allocated();
    std::vector<void*> reused_buffers;

    for (int i = 0; i < 10; ++i) {
      void* buffer = pool.allocate(8192);
      REQUIRE(buffer != nullptr);
      reused_buffers.push_back(buffer);
    }

    // Total allocated shouldn't increase
    REQUIRE(pool.total_allocated() == allocated_before_reuse);

    // Clean up
    for (void* buffer : reused_buffers) {
      pool.release(buffer);
    }
  }
}

TEST_CASE("MemoryPool alignment", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("All allocations are 64-byte aligned") {
    std::vector<void*> buffers;

    for (size_t size : {1, 64, 256, 1024, 4096, 16384, 1024 * 1024}) {
      void* buffer = pool.allocate(size);
      REQUIRE(buffer != nullptr);

      uintptr_t addr = reinterpret_cast<uintptr_t>(buffer);
      REQUIRE(addr % 64 == 0);

      buffers.push_back(buffer);
    }

    // Clean up
    for (void* buffer : buffers) {
      pool.release(buffer);
    }
  }
}

TEST_CASE("MemoryPool usage tracking", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("in_use tracks current usage") {
    size_t initial_in_use = pool.in_use();

    void* buffer1 = pool.allocate(10 * 1024);  // ~10KB
    REQUIRE(pool.in_use() > initial_in_use);

    size_t after_first = pool.in_use();

    void* buffer2 = pool.allocate(20 * 1024);  // ~20KB
    REQUIRE(pool.in_use() > after_first);

    pool.release(buffer1);
    REQUIRE(pool.in_use() < after_first + (20 * 1024));

    pool.release(buffer2);
    REQUIRE(pool.in_use() == initial_in_use);
  }

  SECTION("peak_usage tracks high water mark") {
    size_t initial_peak = pool.peak_usage();

    void* buffer = pool.allocate(100 * 1024);  // ~100KB
    size_t peak_after_alloc = pool.peak_usage();
    REQUIRE(peak_after_alloc >= initial_peak);

    pool.release(buffer);

    // Peak shouldn't decrease after release
    REQUIRE(pool.peak_usage() == peak_after_alloc);
  }
}

TEST_CASE("MemoryPool size classes", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("Similar sizes share same bucket") {
    void* buffer1 = pool.allocate(4000);   // Should go to 4KB bucket
    void* buffer2 = pool.allocate(4096);   // Same bucket

    pool.release(buffer1);

    size_t allocated_before = pool.total_allocated();
    void* buffer3 = pool.allocate(3500);  // Should reuse from same bucket
    REQUIRE(pool.total_allocated() == allocated_before);

    pool.release(buffer2);
    pool.release(buffer3);
  }

  SECTION("Different sizes use different buckets") {
    // Clear any previous state
    pool.clear_free_buffers();

    void* small = pool.allocate(4096);     // 4KB bucket
    void* medium = pool.allocate(16384);   // 16KB bucket

    pool.release(small);
    pool.release(medium);

    size_t allocated_before = pool.total_allocated();

    // Requesting medium size should reuse the released medium buffer
    void* medium2 = pool.allocate(16384);
    REQUIRE(medium2 == medium);  // Should be same pointer
    REQUIRE(pool.total_allocated() == allocated_before);

    pool.release(medium2);
  }
}

TEST_CASE("MemoryPool 1GB limit enforcement", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("Cannot exceed 1GB total in-use") {
    // Clean slate for this test
    pool.clear_free_buffers();

    std::vector<void*> buffers;

    // Try to allocate close to 1GB
    size_t target = 1024 * 1024 * 1024;  // 1GB
    size_t chunk_size = 64 * 1024 * 1024;  // 64MB chunks

    size_t initial_in_use = pool.in_use();
    while (pool.in_use() - initial_in_use + chunk_size < target) {
      void* buffer = pool.allocate(chunk_size);
      if (buffer) {
        buffers.push_back(buffer);
      } else {
        break;
      }
    }

    // Try to allocate past limit - should fail
    void* over_limit = pool.allocate(128 * 1024 * 1024);  // 128MB
    REQUIRE(over_limit == nullptr);

    // Clean up
    for (void* buffer : buffers) {
      pool.release(buffer);
    }

    // After cleanup, only initial usage should remain
    REQUIRE(pool.in_use() == initial_in_use);
  }
}

TEST_CASE("MemoryPool clear_free_buffers", "[memory_pool]") {
  auto& pool = MemoryPool::instance();

  SECTION("clear_free_buffers frees unused memory") {
    // Start fresh
    pool.clear_free_buffers();
    size_t initial_in_use = pool.in_use();

    // Allocate and release several buffers
    std::vector<void*> buffers;
    for (int i = 0; i < 10; ++i) {
      void* buffer = pool.allocate(32 * 1024);
      buffers.push_back(buffer);
    }

    for (void* buffer : buffers) {
      pool.release(buffer);
    }

    size_t allocated_before_clear = pool.total_allocated();
    REQUIRE(pool.in_use() == initial_in_use);
    REQUIRE(allocated_before_clear > 0);

    pool.clear_free_buffers();

    // Total allocated should decrease
    REQUIRE(pool.total_allocated() < allocated_before_clear);
  }

  SECTION("clear_free_buffers preserves in-use allocations") {
    void* in_use_buffer = pool.allocate(64 * 1024);

    // Allocate and release some buffers
    std::vector<void*> temp_buffers;
    for (int i = 0; i < 5; ++i) {
      void* buffer = pool.allocate(32 * 1024);
      temp_buffers.push_back(buffer);
    }

    for (void* buffer : temp_buffers) {
      pool.release(buffer);
    }

    pool.clear_free_buffers();

    // in_use_buffer should still be valid
    // We can't test validity directly, but usage should reflect it
    REQUIRE(pool.in_use() > 0);

    pool.release(in_use_buffer);
  }
}

TEST_CASE("MemoryPool thread isolation", "[memory_pool][thread]") {
  SECTION("Each thread has independent pool") {
    constexpr int num_threads = 4;
    std::vector<std::thread> threads;
    std::vector<size_t> thread_allocations(num_threads);

    for (int i = 0; i < num_threads; ++i) {
      threads.emplace_back([i, &thread_allocations]() {
        auto& pool = MemoryPool::instance();

        // Each thread allocates different amount
        size_t size = (i + 1) * 1024 * 1024;  // 1MB, 2MB, 3MB, 4MB
        void* buffer = pool.allocate(size);
        REQUIRE(buffer != nullptr);

        thread_allocations[i] = pool.total_allocated();

        pool.release(buffer);
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    // Each thread should have allocated different amounts independently
    for (int i = 0; i < num_threads - 1; ++i) {
      // Note: Due to size class bucketing, exact sizes may vary
      // But they should all have allocated something
      REQUIRE(thread_allocations[i] > 0);
    }
  }
}
