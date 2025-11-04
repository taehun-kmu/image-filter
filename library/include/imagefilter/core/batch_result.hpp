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

#ifndef IMAGEFILTER__CORE__BATCH_RESULT_HPP_
#define IMAGEFILTER__CORE__BATCH_RESULT_HPP_

#include <vector>

#include "imagefilter/core/result.hpp"

namespace imagefilter::core {

/**
 * @brief Result type for batch operations with error aggregation.
 *
 * BatchResult contains the results of processing multiple items in a batch
 * operation. It tracks both successful and failed operations, allowing
 * partial success scenarios where some items succeed and others fail.
 *
 * This enables:
 * - Processing to continue even when individual items fail
 * - Comprehensive error reporting after batch completion
 * - Access to both successful results and failure information
 * - Easy iteration over results to handle successes and failures
 *
 * Example usage:
 * @code
 * BatchResult<Image> batch_result = pipeline.applyBatch(images);
 *
 * if (batch_result.hasErrors()) {
 *   std::cout << "Failures: " << batch_result.getFailedCount() << "\n";
 *   for (size_t idx : batch_result.getFailedIndices()) {
 *     std::cout << "Failed at index " << idx << ": "
 *               << batch_result.results[idx].error().message() << "\n";
 *   }
 * }
 *
 * for (size_t i = 0; i < batch_result.results.size(); ++i) {
 *   if (batch_result.results[i].has_value()) {
 *     // Process successful result
 *     saveImage(batch_result.results[i].value(), "output_" + std::to_string(i));
 *   }
 * }
 * @endcode
 *
 * @tparam T The success value type.
 */
template <typename T>
struct BatchResult {
  /**
   * @brief Results for each item in the batch.
   *
   * Index i corresponds to input item i. Each Result is either a success
   * value or an error. The vector size matches the input batch size.
   */
  std::vector<Result<T>> results;

  /**
   * @brief Check if any operation in the batch failed.
   * @return True if at least one result is an error, false if all succeeded.
   */
  bool hasErrors() const noexcept {
    for (const auto& result : results) {
      if (!result.has_value()) {
        return true;
      }
    }
    return false;
  }

  /**
   * @brief Get the number of successful operations.
   * @return Count of results that contain success values.
   */
  size_t getSuccessfulCount() const noexcept {
    size_t count = 0;
    for (const auto& result : results) {
      if (result.has_value()) {
        ++count;
      }
    }
    return count;
  }

  /**
   * @brief Get the number of failed operations.
   * @return Count of results that contain errors.
   */
  size_t getFailedCount() const noexcept {
    return results.size() - getSuccessfulCount();
  }

  /**
   * @brief Get indices of all failed operations.
   * @return Vector of indices where results contain errors.
   */
  std::vector<size_t> getFailedIndices() const {
    std::vector<size_t> failed_indices;
    for (size_t i = 0; i < results.size(); ++i) {
      if (!results[i].has_value()) {
        failed_indices.push_back(i);
      }
    }
    return failed_indices;
  }

  /**
   * @brief Get indices of all successful operations.
   * @return Vector of indices where results contain success values.
   */
  std::vector<size_t> getSuccessfulIndices() const {
    std::vector<size_t> successful_indices;
    for (size_t i = 0; i < results.size(); ++i) {
      if (results[i].has_value()) {
        successful_indices.push_back(i);
      }
    }
    return successful_indices;
  }

  /**
   * @brief Check if all operations succeeded.
   * @return True if all results contain success values, false otherwise.
   */
  bool allSucceeded() const noexcept {
    return !hasErrors();
  }

  /**
   * @brief Check if all operations failed.
   * @return True if all results contain errors, false otherwise.
   */
  bool allFailed() const noexcept {
    return getSuccessfulCount() == 0 && !results.empty();
  }

  /**
   * @brief Get total number of operations in the batch.
   * @return Total size of the batch (successful + failed).
   */
  size_t size() const noexcept {
    return results.size();
  }

  /**
   * @brief Check if batch is empty.
   * @return True if no operations were performed, false otherwise.
   */
  bool empty() const noexcept {
    return results.empty();
  }
};

}  // namespace imagefilter::core

#endif  // IMAGEFILTER__CORE__BATCH_RESULT_HPP_
