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

#ifndef IMAGEFILTER__UTILS__MEMORY_POOL_HPP_
#define IMAGEFILTER__UTILS__MEMORY_POOL_HPP_

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace imagefilter::utils {

/**
 * @brief Thread-local memory pool for efficient buffer allocation.
 *
 * Reduces allocation overhead and improves cache locality by reusing
 * temporary buffers. Each thread has its own independent pool instance
 * via thread_local storage, eliminating synchronization overhead.
 *
 * Features:
 * - Lock-free thread-local allocation
 * - Size-class bucketing for efficient reuse
 * - 64-byte alignment for cache efficiency
 * - 1GB per-thread limit enforcement
 * - FIFO reuse for better cache locality
 *
 * Usage:
 * @code
 * auto& pool = MemoryPool::instance();
 * void* buffer = pool.allocate(1024 * 1024);  // 1MB
 * // ... use buffer ...
 * pool.release(buffer);  // Return to pool for reuse
 * @endcode
 *
 * @note Buffers are NOT zeroed on allocation for performance.
 * @note Calling release() with non-pool pointers is undefined behavior.
 * @note Pool destructs at thread exit, freeing all managed buffers.
 */
class MemoryPool {
 public:
  /**
   * @brief Get the thread-local pool instance.
   * @return Reference to this thread's memory pool.
   */
  static MemoryPool& instance() noexcept;

  /**
   * @brief Allocate an aligned buffer from the pool.
   *
   * Attempts to reuse a buffer from the free list. If none available,
   * allocates new memory. All returned pointers are 64-byte aligned.
   *
   * @param bytes Number of bytes to allocate (must be > 0).
   * @return Aligned pointer to buffer, or nullptr if allocation fails
   *         or would exceed 1GB limit.
   *
   * @note Does NOT zero the buffer (uninitialized memory).
   * @note Returns nullptr if total usage would exceed 1GB.
   */
  void* allocate(size_t bytes) noexcept;

  /**
   * @brief Return a buffer to the pool for reuse.
   *
   * Buffer is added to the appropriate size-class free list and may be
   * reused for future allocations.
   *
   * @param ptr Pointer returned by allocate() (must not be nullptr).
   *
   * @warning Passing a non-pool pointer causes undefined behavior.
   * @warning Double-release causes undefined behavior.
   * @note Safe to call with nullptr (no-op).
   */
  void release(void* ptr) noexcept;

  /**
   * @brief Get total bytes currently allocated (in-use + free).
   * @return Total managed memory in bytes.
   */
  size_t total_allocated() const noexcept { return total_allocated_; }

  /**
   * @brief Get peak memory usage (high water mark).
   * @return Maximum total_allocated value seen.
   */
  size_t peak_usage() const noexcept { return peak_usage_; }

  /**
   * @brief Get number of bytes currently in use (not in free list).
   * @return In-use memory in bytes.
   */
  size_t in_use() const noexcept { return in_use_; }

  /**
   * @brief Clear all free buffers, returning memory to OS.
   *
   * Does NOT affect in-use allocations. Useful for reducing memory
   * footprint between processing batches.
   */
  void clear_free_buffers() noexcept;

  // Non-copyable, non-movable (singleton)
  MemoryPool(const MemoryPool&) = delete;
  MemoryPool& operator=(const MemoryPool&) = delete;
  MemoryPool(MemoryPool&&) = delete;
  MemoryPool& operator=(MemoryPool&&) = delete;

  ~MemoryPool();

 private:
  /**
   * @brief Private constructor (use instance() to access).
   */
  MemoryPool() noexcept;

  /**
   * @brief Buffer metadata stored alongside each allocation.
   */
  struct BufferInfo {
    size_t size;       ///< Original requested size
    void* base_ptr;    ///< Original malloc pointer (for free())
    uint32_t bucket;   ///< Size class bucket index
  };

  /**
   * @brief Get size class bucket index for a given size.
   * @param bytes Allocation size.
   * @return Bucket index (0-based).
   */
  static uint32_t get_bucket(size_t bytes) noexcept;

  /**
   * @brief Align size up to next bucket boundary.
   * @param bytes Original size.
   * @return Aligned size for bucket.
   */
  static size_t align_size(size_t bytes) noexcept;

  /**
   * @brief Update peak usage tracking.
   */
  void update_peak_usage() noexcept;

  // Constants
  static constexpr size_t kAlignment = 64;           ///< Cache line alignment
  static constexpr size_t kMaxTotalBytes = 1ULL << 30;  ///< 1GB limit
  static constexpr size_t kNumBuckets = 32;           ///< Number of size classes

  // Size-class free lists (FIFO for cache locality)
  std::vector<void*> free_lists_[kNumBuckets];

  // Usage tracking
  size_t total_allocated_ = 0;  ///< Total managed memory
  size_t in_use_ = 0;           ///< Memory currently in use
  size_t peak_usage_ = 0;       ///< High water mark

  // Metadata: track all allocations for proper cleanup
  std::vector<BufferInfo> all_allocations_;
};

}  // namespace imagefilter::utils

#endif  // IMAGEFILTER__UTILS__MEMORY_POOL_HPP_
