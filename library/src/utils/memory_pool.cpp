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

#include "imagefilter/utils/memory_pool.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace imagefilter::utils {

// Thread-local instance
MemoryPool& MemoryPool::instance() noexcept {
  thread_local MemoryPool pool;
  return pool;
}

MemoryPool::MemoryPool() noexcept {
  // Pre-allocate free list vectors to avoid reallocation
  for (auto& free_list : free_lists_) {
    free_list.reserve(16);  // Expect ~16 buffers per bucket
  }
  all_allocations_.reserve(128);  // Expect ~128 total allocations
}

MemoryPool::~MemoryPool() {
  // Free all managed buffers
  for (const auto& info : all_allocations_) {
    std::free(info.base_ptr);
  }
}

uint32_t MemoryPool::get_bucket(size_t bytes) noexcept {
  // Size classes: 4KB, 8KB, 16KB, 32KB, ..., up to ~8GB
  // Bucket 0: 0-4KB
  // Bucket 1: 4KB-8KB
  // Bucket N: (2^(N+11)) to (2^(N+12)) bytes

  if (bytes == 0) return 0;

  // Find highest bit set (log2)
  size_t size = bytes;
  uint32_t bucket = 0;

  // Align to 4KB minimum bucket (12 bits = 4096 bytes)
  if (size <= (1ULL << 12)) {
    return 0;
  }

  // Find log2(size) - 12
  size >>= 12;
  while (size > 0) {
    size >>= 1;
    ++bucket;
  }

  return std::min(bucket, static_cast<uint32_t>(kNumBuckets - 1));
}

size_t MemoryPool::align_size(size_t bytes) noexcept {
  // Round up to next bucket size
  if (bytes == 0) return 1ULL << 12;  // 4KB minimum

  uint32_t bucket = get_bucket(bytes);
  return 1ULL << (bucket + 12);
}

void MemoryPool::update_peak_usage() noexcept {
  if (total_allocated_ > peak_usage_) {
    peak_usage_ = total_allocated_;
  }
}

void* MemoryPool::allocate(size_t bytes) noexcept {
  if (bytes == 0) {
    return nullptr;
  }

  // Align size to bucket
  size_t aligned_size = align_size(bytes);
  uint32_t bucket = get_bucket(bytes);

  // Check 1GB limit
  if (in_use_ + aligned_size > kMaxTotalBytes) {
    std::cerr << "MemoryPool: allocation would exceed 1GB limit ("
              << in_use_ << " + " << aligned_size << " > " << kMaxTotalBytes
              << ")" << std::endl;
    return nullptr;
  }

  // Try to reuse from free list (FIFO)
  if (!free_lists_[bucket].empty()) {
    void* ptr = free_lists_[bucket].back();
    free_lists_[bucket].pop_back();
    in_use_ += aligned_size;
    update_peak_usage();
    return ptr;
  }

  // Allocate new buffer with extra space for alignment
  void* base_ptr = std::malloc(aligned_size + kAlignment);
  if (!base_ptr) {
    std::cerr << "MemoryPool: malloc failed for " << aligned_size << " bytes"
              << std::endl;
    return nullptr;
  }

  // Align pointer
  uintptr_t addr = reinterpret_cast<uintptr_t>(base_ptr);
  uintptr_t aligned_addr = (addr + kAlignment - 1) & ~(kAlignment - 1);
  void* aligned_ptr = reinterpret_cast<void*>(aligned_addr);

  // Store metadata
  BufferInfo info;
  info.size = aligned_size;
  info.base_ptr = base_ptr;
  info.bucket = bucket;
  all_allocations_.push_back(info);

  // Update tracking
  total_allocated_ += aligned_size;
  in_use_ += aligned_size;
  update_peak_usage();

  return aligned_ptr;
}

void MemoryPool::release(void* ptr) noexcept {
  if (!ptr) {
    return;  // nullptr is no-op
  }

  // Find matching allocation
  // In real implementation, we'd use a hash map for O(1) lookup
  // For now, linear search is acceptable for moderate allocation counts
  for (const auto& info : all_allocations_) {
    uintptr_t base_addr = reinterpret_cast<uintptr_t>(info.base_ptr);
    uintptr_t aligned_addr = (base_addr + kAlignment - 1) & ~(kAlignment - 1);
    void* aligned_ptr = reinterpret_cast<void*>(aligned_addr);

    if (aligned_ptr == ptr) {
      // Return to free list
      free_lists_[info.bucket].push_back(ptr);
      in_use_ -= info.size;
      return;
    }
  }

  // If we get here, pointer wasn't allocated by this pool
  std::cerr << "MemoryPool: release() called with non-pool pointer"
            << std::endl;
}

void MemoryPool::clear_free_buffers() noexcept {
  // Build set of in-use pointers for quick lookup
  std::vector<void*> in_use_ptrs;
  for (auto& free_list : free_lists_) {
    in_use_ptrs.reserve(in_use_ptrs.size() + free_list.size());
  }

  // Mark all free buffers
  for (auto& free_list : free_lists_) {
    for (void* ptr : free_list) {
      in_use_ptrs.push_back(ptr);
    }
    free_list.clear();
  }

  // Free buffers that are in free lists
  auto new_end = std::remove_if(
      all_allocations_.begin(), all_allocations_.end(),
      [&in_use_ptrs, this](const BufferInfo& info) {
        uintptr_t base_addr = reinterpret_cast<uintptr_t>(info.base_ptr);
        uintptr_t aligned_addr = (base_addr + kAlignment - 1) & ~(kAlignment - 1);
        void* aligned_ptr = reinterpret_cast<void*>(aligned_addr);

        bool is_free = std::find(in_use_ptrs.begin(), in_use_ptrs.end(),
                                 aligned_ptr) != in_use_ptrs.end();

        if (is_free) {
          std::free(info.base_ptr);
          total_allocated_ -= info.size;
          return true;  // Remove from all_allocations_
        }
        return false;
      });

  all_allocations_.erase(new_end, all_allocations_.end());
}

}  // namespace imagefilter::utils
