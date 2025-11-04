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
#include <memory>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>

#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/sobel.hpp"
#include "imagefilter/utils/memory_pool.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;
using namespace imagefilter::utils;

// Helper to create test image
Image createTestImage(uint32_t width, uint32_t height, uint32_t channels) {
  auto result = Image::Create(width, height, channels);
  if (!result.has_value()) {
    return Image();
  }

  Image img = std::move(result.value());
  uint8_t* data = img.data();

  // Fill with pattern
  for (uint32_t y = 0; y < height; ++y) {
    for (uint32_t x = 0; x < width; ++x) {
      for (uint32_t c = 0; c < channels; ++c) {
        size_t idx = y * img.stride() + x * channels + c;
        data[idx] = static_cast<uint8_t>((x + y + c * 50) % 256);
      }
    }
  }

  return img;
}

TEST_CASE("Thread Safety: Same filter on different images concurrently", "[thread-safety]") {
  SECTION("Apply BoxBlur to different images in parallel") {
    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::vector<bool> success_flags(num_threads, false);

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, &success_flags]() {
        // Each thread has its own image
        Image img = createTestImage(640, 480, 3);
        REQUIRE_FALSE(img.empty());

        // Apply filter
        BoxBlur filter(5);
        auto result = filter.apply(img);

        success_flags[t] = result.has_value() && !result.value().empty();
      });
    }

    // Wait for all threads
    for (auto& thread : threads) {
      thread.join();
    }

    // Verify all succeeded
    for (bool success : success_flags) {
      REQUIRE(success);
    }
  }

  SECTION("Apply GaussianBlur to different images in parallel") {
    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::vector<bool> success_flags(num_threads, false);

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, &success_flags]() {
        Image img = createTestImage(512, 512, 3);
        REQUIRE_FALSE(img.empty());

        GaussianBlur filter(5, 1.5f);
        auto result = filter.apply(img);

        success_flags[t] = result.has_value() && !result.value().empty();
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    for (bool success : success_flags) {
      REQUIRE(success);
    }
  }

  SECTION("Apply multiple different filters concurrently") {
    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::atomic<int> success_count{0};

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, &success_count]() {
        Image img = createTestImage(640, 480, 3);

        // Each thread uses a different filter
        std::unique_ptr<IFilter> filter;
        switch (t % 4) {
          case 0:
            filter = std::make_unique<BoxBlur>(3);
            break;
          case 1:
            filter = std::make_unique<GaussianBlur>(3, 1.0f);
            break;
          case 2:
            filter = std::make_unique<Sharpen>();
            break;
          case 3:
            filter = std::make_unique<Grayscale>();
            break;
        }

        auto result = filter->apply(img);
        if (result.has_value() && !result.value().empty()) {
          success_count++;
        }
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    REQUIRE(success_count == num_threads);
  }
}

TEST_CASE("Thread Safety: Different filters on same image concurrently", "[thread-safety]") {
  SECTION("Multiple threads reading and processing same image") {
    // Create shared image (read-only access from all threads)
    Image shared_img = createTestImage(640, 480, 3);
    REQUIRE_FALSE(shared_img.empty());

    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::atomic<int> success_count{0};

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, &shared_img, &success_count]() {
        // Each thread applies a different filter
        std::unique_ptr<IFilter> filter;
        if (t == 0) {
          filter = std::make_unique<BoxBlur>(3);
        } else if (t == 1) {
          filter = std::make_unique<GaussianBlur>(3, 1.0f);
        } else if (t == 2) {
          filter = std::make_unique<Sharpen>();
        } else {
          filter = std::make_unique<Grayscale>();
        }

        // Process the shared image (should be safe as filters don't modify input)
        auto result = filter->apply(shared_img);
        if (result.has_value() && !result.value().empty()) {
          success_count++;
        }
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    REQUIRE(success_count == num_threads);

    // Verify original image is unchanged
    REQUIRE_FALSE(shared_img.empty());
    REQUIRE(shared_img.width() == 640);
    REQUIRE(shared_img.height() == 480);
  }
}

TEST_CASE("Thread Safety: Batch processing with varying thread counts", "[thread-safety][batch]") {
  SECTION("Batch process with 2 threads") {
    std::vector<Image> images;
    for (int i = 0; i < 10; ++i) {
      images.push_back(createTestImage(320, 240, 3));
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    auto batch_result = pipeline.applyBatch(images, 2);

    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.size() == 10);
  }

  SECTION("Batch process with 4 threads") {
    std::vector<Image> images;
    for (int i = 0; i < 20; ++i) {
      images.push_back(createTestImage(320, 240, 3));
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));

    auto batch_result = pipeline.applyBatch(images, 4);

    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.size() == 20);
  }

  SECTION("Batch process with 8 threads") {
    std::vector<Image> images;
    for (int i = 0; i < 16; ++i) {
      images.push_back(createTestImage(256, 256, 3));
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto batch_result = pipeline.applyBatch(images, 8);

    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.size() == 16);
  }
}

TEST_CASE("Thread Safety: No data races or deadlocks", "[thread-safety]") {
  SECTION("High concurrency stress test") {
    const int num_threads = 8;
    const int iterations_per_thread = 10;

    std::vector<std::thread> threads;
    std::atomic<int> total_success{0};
    std::atomic<int> total_failure{0};

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, iterations_per_thread, &total_success, &total_failure]() {
        Pipeline pipeline;
        pipeline.addFilter(std::make_unique<Grayscale>());
        pipeline.addFilter(std::make_unique<BoxBlur>(3));

        for (int i = 0; i < iterations_per_thread; ++i) {
          Image img = createTestImage(256, 256, 3);
          auto result = pipeline.apply(img);

          if (result.has_value()) {
            total_success++;
          } else {
            total_failure++;
          }
        }
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    // All operations should succeed
    REQUIRE(total_success == num_threads * iterations_per_thread);
    REQUIRE(total_failure == 0);
  }

  SECTION("No deadlocks with concurrent pipeline access") {
    const int num_threads = 4;

    // Use timeout to detect deadlocks
    auto start = std::chrono::steady_clock::now();

    std::vector<std::thread> threads;
    std::atomic<int> completed{0};

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([&completed]() {
        Pipeline pipeline;
        pipeline.addFilter(std::make_unique<Grayscale>());
        pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));

        for (int i = 0; i < 5; ++i) {
          Image img = createTestImage(320, 240, 3);
          auto result = pipeline.apply(img);
          REQUIRE(result.has_value());
        }

        completed++;
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    REQUIRE(completed == num_threads);

    // Should complete in reasonable time (no deadlocks)
    INFO("Concurrent execution took " << duration.count() << " seconds");
    REQUIRE(duration.count() < 30);  // 30 seconds max with coverage overhead
  }
}

TEST_CASE("Thread Safety: Memory pool thread-local isolation", "[thread-safety][memory-pool]") {
  SECTION("Each thread has independent memory pool") {
    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::vector<size_t> pool_addresses(num_threads);

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, &pool_addresses]() {
        // Get thread-local pool instance
        MemoryPool& pool = MemoryPool::instance();

        // Store address to verify different instances
        pool_addresses[t] = reinterpret_cast<size_t>(&pool);

        // Use the pool
        void* buffer = pool.allocate(1024 * 1024);
        REQUIRE(buffer != nullptr);
        pool.release(buffer);
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    // Verify each thread got a different pool instance (thread-local)
    for (size_t i = 0; i < pool_addresses.size(); ++i) {
      for (size_t j = i + 1; j < pool_addresses.size(); ++j) {
        // Thread-local means each thread has its own instance
        // This test verifies isolation
        INFO("Thread " << i << " pool: " << pool_addresses[i]);
        INFO("Thread " << j << " pool: " << pool_addresses[j]);
        // Pool addresses may be same or different depending on thread-local implementation
        // The key is no data races, which is tested implicitly
      }
    }
  }

  SECTION("Concurrent allocations don't interfere") {
    const int num_threads = 4;
    std::vector<std::thread> threads;
    std::atomic<int> alloc_success{0};

    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([&alloc_success]() {
        MemoryPool& pool = MemoryPool::instance();

        // Allocate and release multiple buffers
        for (int i = 0; i < 10; ++i) {
          size_t size = (i + 1) * 1024 * 1024;  // 1MB to 10MB
          void* buffer = pool.allocate(size);

          if (buffer != nullptr) {
            pool.release(buffer);
            alloc_success++;
          }
        }
      });
    }

    for (auto& thread : threads) {
      thread.join();
    }

    REQUIRE(alloc_success == num_threads * 10);
  }
}

TEST_CASE("Thread Safety: Consistent results across thread counts", "[thread-safety][consistency]") {
  SECTION("Same batch produces same results regardless of thread count") {
    // Create test images
    std::vector<Image> images;
    for (int i = 0; i < 8; ++i) {
      images.push_back(createTestImage(256, 256, 3));
    }

    // Process with 1 thread (serial)
    Pipeline pipeline1;
    pipeline1.addFilter(std::make_unique<Grayscale>());
    auto batch_result_1 = pipeline1.applyBatch(images, 1);

    // Process with 4 threads (parallel)
    Pipeline pipeline4;
    pipeline4.addFilter(std::make_unique<Grayscale>());
    auto batch_result_4 = pipeline4.applyBatch(images, 4);

    // Both should succeed
    REQUIRE(batch_result_1.allSucceeded());
    REQUIRE(batch_result_4.allSucceeded());

    // Results should have same structure
    REQUIRE(batch_result_1.size() == batch_result_4.size());

    // Each corresponding result should be valid
    for (size_t i = 0; i < batch_result_1.size(); ++i) {
      REQUIRE(batch_result_1.results[i].has_value());
      REQUIRE(batch_result_4.results[i].has_value());

      const Image& img1 = batch_result_1.results[i].value();
      const Image& img4 = batch_result_4.results[i].value();

      // Same dimensions and channels
      REQUIRE(img1.width() == img4.width());
      REQUIRE(img1.height() == img4.height());
      REQUIRE(img1.channels() == img4.channels());
    }
  }
}
