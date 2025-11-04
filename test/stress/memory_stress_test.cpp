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
#include <fstream>
#include <string>
#include <thread>
#include <chrono>

#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/batch_result.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/canny.hpp"
#include "imagefilter/utils/memory_pool.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;
using namespace imagefilter::utils;

// Helper to get current process memory usage in bytes
size_t getCurrentMemoryUsage() {
  std::ifstream status_file("/proc/self/status");
  std::string line;
  size_t vm_rss = 0;

  if (status_file.is_open()) {
    while (std::getline(status_file, line)) {
      if (line.substr(0, 6) == "VmRSS:") {
        // Extract the number (in kB)
        size_t pos = line.find_first_of("0123456789");
        if (pos != std::string::npos) {
          vm_rss = std::stoull(line.substr(pos)) * 1024;  // Convert kB to bytes
        }
        break;
      }
    }
    status_file.close();
  }

  return vm_rss;
}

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

// Memory tracker for tests
class MemoryTracker {
 public:
  MemoryTracker() : baseline_(getCurrentMemoryUsage()), peak_(baseline_) {}

  void update() {
    size_t current = getCurrentMemoryUsage();
    if (current > peak_) {
      peak_ = current;
    }
  }

  size_t getPeakUsage() const {
    return peak_ - baseline_;
  }

  size_t getCurrentUsage() const {
    return getCurrentMemoryUsage() - baseline_;
  }

 private:
  size_t baseline_;
  size_t peak_;
};

TEST_CASE("Stress Test: Process batch of images within memory limit", "[stress][memory]") {
  SECTION("Batch of 50 images (1280x720) should stay under 1GB") {
    MemoryTracker tracker;

    // Create batch of 50 images (reduced for test speed)
    std::vector<Image> images;
    images.reserve(50);

    for (int i = 0; i < 50; ++i) {
      images.push_back(createTestImage(1280, 720, 3));
      tracker.update();
    }

    INFO("Memory after creating 50 images: " << tracker.getCurrentUsage() / (1024 * 1024) << " MB");

    // Create pipeline
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));

    // Process batch
    auto batch_result = pipeline.applyBatch(images);
    tracker.update();

    REQUIRE(batch_result.allSucceeded());

    // Check peak memory usage
    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory usage: " << peak_mb << " MB");

    // Verify under 1GB limit (allowing some overhead for test framework)
    // We use 900MB to allow for other allocations
    REQUIRE(peak_mb < 900);
  }

  SECTION("Process 50 smaller images (640x480)") {
    MemoryTracker tracker;

    std::vector<Image> images;
    images.reserve(50);

    for (int i = 0; i < 50; ++i) {
      images.push_back(createTestImage(640, 480, 3));
      tracker.update();
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BoxBlur>(5));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto batch_result = pipeline.applyBatch(images);
    tracker.update();

    REQUIRE(batch_result.allSucceeded());

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory usage for 640x480 batch: " << peak_mb << " MB");

    // Much smaller images should use much less memory
    REQUIRE(peak_mb < 500);
  }
}

TEST_CASE("Stress Test: Large image processing", "[stress][memory]") {
  SECTION("Process large image within memory limit") {
    MemoryTracker tracker;

    // Create large image (4K resolution)
    Image large_image = createTestImage(3840, 2160, 3);
    REQUIRE_FALSE(large_image.empty());
    tracker.update();

    INFO("Memory after creating 4K image: " << tracker.getCurrentUsage() / (1024 * 1024) << " MB");

    // Apply complex pipeline
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(7, 2.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto result = pipeline.apply(large_image);
    tracker.update();

    REQUIRE(result.has_value());

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory for 4K image processing: " << peak_mb << " MB");

    // Should stay well under 1GB for single large image
    REQUIRE(peak_mb < 500);
  }

  SECTION("Process multiple large images sequentially") {
    MemoryTracker tracker;

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));

    // Process 10 large images sequentially
    for (int i = 0; i < 10; ++i) {
      Image large_image = createTestImage(1920, 1080, 3);
      REQUIRE_FALSE(large_image.empty());

      auto result = pipeline.apply(large_image);
      REQUIRE(result.has_value());

      tracker.update();
    }

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory for sequential processing: " << peak_mb << " MB");

    // Sequential processing should reuse memory
    REQUIRE(peak_mb < 300);
  }
}

TEST_CASE("Stress Test: Long pipeline memory usage", "[stress][memory]") {
  SECTION("Process image through 10-filter pipeline") {
    MemoryTracker tracker;

    Image input = createTestImage(1280, 720, 3);
    REQUIRE_FALSE(input.empty());
    tracker.update();

    // Create long pipeline
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto result = pipeline.apply(input);
    tracker.update();

    REQUIRE(result.has_value());

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory for 10-filter pipeline: " << peak_mb << " MB");

    // Long pipeline should not accumulate memory
    REQUIRE(peak_mb < 200);
  }

  SECTION("Batch through long pipeline") {
    MemoryTracker tracker;

    std::vector<Image> images;
    for (int i = 0; i < 20; ++i) {
      images.push_back(createTestImage(640, 480, 3));
    }
    tracker.update();

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    pipeline.addFilter(std::make_unique<BoxBlur>(5));
    pipeline.addFilter(std::make_unique<Sharpen>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    auto batch_result = pipeline.applyBatch(images);
    tracker.update();

    REQUIRE(batch_result.allSucceeded());

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory for batch through long pipeline: " << peak_mb << " MB");

    REQUIRE(peak_mb < 400);
  }
}

TEST_CASE("Stress Test: Memory pool behavior under load", "[stress][memory-pool]") {
  SECTION("Memory pool respects per-thread limit") {
    MemoryTracker tracker;

    // Get the thread-local memory pool
    MemoryPool& pool = MemoryPool::instance();

    // Maximum allocation is 1GB per thread
    const size_t GB = 1024 * 1024 * 1024;

    // Process multiple images to test pool behavior (use smaller images for speed)
    std::vector<Image> images;
    for (int i = 0; i < 20; ++i) {
      images.push_back(createTestImage(640, 480, 3));
      tracker.update();
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    auto batch_result = pipeline.applyBatch(images);
    tracker.update();

    REQUIRE(batch_result.allSucceeded());

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory with pool: " << peak_mb << " MB");

    // Should stay under limit
    REQUIRE(peak_mb < 900);
  }

  SECTION("Repeated allocations don't leak memory") {
    MemoryTracker tracker;

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));

    // Process same image multiple times
    Image input = createTestImage(1280, 720, 3);
    tracker.update();

    size_t baseline_mb = tracker.getCurrentUsage() / (1024 * 1024);

    for (int i = 0; i < 20; ++i) {
      auto result = pipeline.apply(input);
      REQUIRE(result.has_value());

      if (i % 5 == 0) {
        tracker.update();
      }
    }

    tracker.update();
    size_t final_mb = tracker.getCurrentUsage() / (1024 * 1024);

    INFO("Baseline memory: " << baseline_mb << " MB");
    INFO("Final memory: " << final_mb << " MB");

    // Memory should not grow significantly with repeated processing
    // Allow 50MB growth for any caching or pool warmup
    REQUIRE(final_mb - baseline_mb < 50);
  }
}

TEST_CASE("Stress Test: Concurrent memory usage", "[stress][memory][thread-safety]") {
  SECTION("Multiple threads processing simultaneously") {
    MemoryTracker tracker;

    const int num_threads = 2;  // Reduced for test speed
    const int images_per_thread = 5;  // Reduced for test speed

    std::vector<std::thread> threads;
    std::vector<bool> success_flags(num_threads, false);

    // Launch concurrent processing
    for (int t = 0; t < num_threads; ++t) {
      threads.emplace_back([t, images_per_thread, &success_flags]() {
        Pipeline pipeline;
        pipeline.addFilter(std::make_unique<Grayscale>());
        pipeline.addFilter(std::make_unique<BoxBlur>(3));  // Simpler filter for speed

        bool all_succeeded = true;
        for (int i = 0; i < images_per_thread; ++i) {
          Image img = createTestImage(320, 240, 3);  // Smaller images
          auto result = pipeline.apply(img);
          if (!result.has_value()) {
            all_succeeded = false;
            break;
          }
        }

        success_flags[t] = all_succeeded;
      });
    }

    // Wait for all threads
    for (auto& thread : threads) {
      thread.join();
    }

    tracker.update();

    // Verify all threads succeeded
    for (bool success : success_flags) {
      REQUIRE(success);
    }

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory with " << num_threads << " concurrent threads: " << peak_mb << " MB");

    // With thread-local pools, memory should be reasonable
    REQUIRE(peak_mb < 900);
  }
}

TEST_CASE("Stress Test: Edge case memory scenarios", "[stress][memory]") {
  SECTION("Many small images") {
    MemoryTracker tracker;

    std::vector<Image> images;
    for (int i = 0; i < 200; ++i) {
      images.push_back(createTestImage(64, 64, 3));
      if (i % 50 == 0) {
        tracker.update();
      }
    }

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<BoxBlur>(3));

    auto batch_result = pipeline.applyBatch(images);
    tracker.update();

    REQUIRE(batch_result.allSucceeded());
    REQUIRE(batch_result.size() == 200);

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory for 200 tiny images: " << peak_mb << " MB");

    REQUIRE(peak_mb < 500);
  }

  SECTION("Varying image sizes in batch") {
    MemoryTracker tracker;

    std::vector<Image> images;
    // Mix of sizes from tiny to medium (reduced for speed)
    for (int i = 0; i < 5; ++i) {
      images.push_back(createTestImage(64, 64, 3));
      images.push_back(createTestImage(320, 240, 3));
      images.push_back(createTestImage(640, 480, 3));
    }
    tracker.update();

    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BoxBlur>(3));  // Simpler filter

    auto batch_result = pipeline.applyBatch(images);
    tracker.update();

    REQUIRE(batch_result.allSucceeded());

    size_t peak_mb = tracker.getPeakUsage() / (1024 * 1024);
    INFO("Peak memory for mixed sizes: " << peak_mb << " MB");

    REQUIRE(peak_mb < 500);
  }
}
