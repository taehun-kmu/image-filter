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

#ifndef IMAGEFILTER__IO__MOCK_ADAPTER_HPP_
#define IMAGEFILTER__IO__MOCK_ADAPTER_HPP_

#include <string>

#include "imagefilter/io/format_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::io {

/**
 * @brief Mock implementation of FormatAdapter for testing.
 *
 * MockAdapter provides a simple in-memory implementation that can be
 * configured to return specific results for testing purposes.
 *
 * Behavior modes:
 * - Normal mode: Creates small test images on read, accepts any write
 * - Error mode: Returns configured error code for read/write operations
 *
 * Thread-safe and stateless like all FormatAdapter implementations.
 */
class MockAdapter : public FormatAdapter {
 public:
  /**
   * @brief Create a MockAdapter with normal behavior.
   */
  MockAdapter() noexcept
      : should_fail_(false),
        error_code_(core::ErrorCode::kSuccess) {}

  /**
   * @brief Create a MockAdapter that fails with specified error.
   * @param error_code The error code to return on read/write operations.
   */
  explicit MockAdapter(core::ErrorCode error_code) noexcept
      : should_fail_(true),
        error_code_(error_code) {}

  ~MockAdapter() override = default;

  // Move operations
  MockAdapter(MockAdapter&&) noexcept = default;
  MockAdapter& operator=(MockAdapter&&) noexcept = default;

  /**
   * @brief Mock read operation.
   *
   * Normal mode: Creates a small 4x4 RGB test image with all pixels set to 0.
   * Error mode: Returns configured error.
   *
   * @param path File path (ignored in mock, but validated for emptiness).
   * @return Result<core::Image> with test image or error.
   */
  core::Result<core::Image> read(const std::string& path) const override {
    // Validate path is not empty
    if (path.empty()) {
      return core::Result<core::Image>(core::Error(
          core::ErrorCode::kInvalidArgument,
          "Path cannot be empty"
      ));
    }

    // Return error if configured to fail
    if (should_fail_) {
      return core::Result<core::Image>(core::Error(
          error_code_,
          "Mock adapter configured to fail"
      ));
    }

    // Create a small test image (4x4 RGB)
    auto result = core::Image::Create(4, 4, 3);
    if (!result.has_value()) {
      return result;
    }

    // Initialize pixels to zero
    core::Image img = std::move(result.value());
    std::memset(img.data(), 0, img.size());

    return core::Result<core::Image>(std::move(img));
  }

  /**
   * @brief Mock write operation.
   *
   * Normal mode: Validates image and returns success.
   * Error mode: Returns configured error.
   *
   * @param img Image to write (must not be empty).
   * @param path File path (ignored in mock, but validated for emptiness).
   * @return Result<void> indicating success or error.
   */
  core::Result<void> write(
      const core::Image& img,
      const std::string& path
  ) const override {
    // Validate inputs
    if (img.empty()) {
      return core::Result<void>(core::Error(
          core::ErrorCode::kInvalidArgument,
          "Image cannot be empty"
      ));
    }

    if (path.empty()) {
      return core::Result<void>(core::Error(
          core::ErrorCode::kInvalidArgument,
          "Path cannot be empty"
      ));
    }

    // Return error if configured to fail
    if (should_fail_) {
      return core::Result<void>(core::Error(
          error_code_,
          "Mock adapter configured to fail"
      ));
    }

    // Success
    return core::Result<void>();
  }

 private:
  bool should_fail_;
  core::ErrorCode error_code_;
};

}  // namespace imagefilter::io

#endif  // IMAGEFILTER__IO__MOCK_ADAPTER_HPP_
