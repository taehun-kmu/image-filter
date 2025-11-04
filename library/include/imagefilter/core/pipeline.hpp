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

#ifndef IMAGEFILTER__CORE__PIPELINE_HPP_
#define IMAGEFILTER__CORE__PIPELINE_HPP_

#include <memory>
#include <vector>

#include "imagefilter/core/batch_result.hpp"
#include "imagefilter/core/ifilter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::core {

/**
 * @brief Pipeline for sequential composition of multiple filters.
 *
 * Pipeline enables complex image transformation workflows by chaining
 * multiple filters together. Filters are applied sequentially, with each
 * filter's output becoming the input to the next filter.
 *
 * The pipeline is immutable after construction - filters can only be added
 * during the building phase. This ensures thread-safety when applying the
 * pipeline to multiple images.
 *
 * Error handling:
 * - If any filter in the pipeline fails, the entire pipeline fails
 * - Error is propagated immediately without executing remaining filters
 * - Original input image is never modified (non-destructive operations)
 *
 * Example usage:
 * @code
 * Pipeline pipeline;
 * pipeline.addFilter(std::make_unique<Grayscale>());
 * pipeline.addFilter(std::make_unique<BoxBlur>(5));
 * pipeline.addFilter(std::make_unique<Sharpen>());
 *
 * Result<Image> result = pipeline.apply(input_image);
 * if (result.has_value()) {
 *   // Use processed image
 * }
 * @endcode
 */
class Pipeline {
 public:
  /**
   * @brief Construct an empty pipeline.
   */
  Pipeline() noexcept = default;

  // Delete copy operations (unique_ptr makes this non-copyable)
  Pipeline(const Pipeline&) = delete;
  Pipeline& operator=(const Pipeline&) = delete;

  // Move operations
  Pipeline(Pipeline&& other) noexcept = default;
  Pipeline& operator=(Pipeline&& other) noexcept = default;

  ~Pipeline() = default;

  /**
   * @brief Add a filter to the end of the pipeline.
   *
   * Filters are executed in the order they are added. The filter is moved
   * into the pipeline and will be owned by the Pipeline object.
   *
   * @param filter Unique pointer to the filter to add (must not be nullptr).
   *
   * @note After adding filters, use apply() to execute the pipeline.
   * @note Filters cannot be removed once added.
   */
  void addFilter(std::unique_ptr<IFilter> filter);

  /**
   * @brief Apply all filters in the pipeline sequentially.
   *
   * Executes each filter in order, passing the output of each filter as
   * input to the next. If any filter fails, the pipeline stops immediately
   * and returns the error.
   *
   * Pipeline execution:
   * 1. Start with input image
   * 2. Apply first filter -> get intermediate result
   * 3. Apply second filter to intermediate result -> get next result
   * 4. Continue until all filters applied or error occurs
   * 5. Return final result or first error encountered
   *
   * @param input Input image to process (must be non-empty).
   * @return Result<Image> containing final processed image or error.
   *
   * @note This method is const - pipeline is immutable during execution.
   * @note Input image is not modified (passed by const reference).
   * @note Returns error if pipeline is empty.
   * @note Returns error if any filter in the chain fails.
   * @note Thread-safe: multiple threads can call apply() concurrently.
   */
  Result<Image> apply(const Image& input) const;

  /**
   * @brief Get the number of filters in the pipeline.
   * @return Number of filters.
   */
  size_t size() const noexcept { return filters_.size(); }

  /**
   * @brief Check if the pipeline is empty (no filters).
   * @return True if pipeline has no filters, false otherwise.
   */
  bool empty() const noexcept { return filters_.empty(); }

  /**
   * @brief Apply the pipeline to a batch of images in parallel.
   *
   * Processes multiple images using OpenMP parallelization. Each image is
   * processed independently through the entire pipeline. Results are
   * aggregated with comprehensive error tracking.
   *
   * Processing behavior:
   * - Images are processed in parallel using OpenMP
   * - Each thread processes complete pipeline for one or more images
   * - Failures do not stop processing of other images
   * - All results (success and failure) are collected
   * - Order of results matches order of input images
   *
   * Thread safety:
   * - Pipeline is const (immutable during execution)
   * - Each thread works on independent images
   * - No shared mutable state between threads
   * - Filters must be thread-safe (IFilter contract)
   *
   * @param images Vector of input images to process (must not be empty).
   * @param fail_fast If true, stop processing on first error (default: false).
   * @return BatchResult<Image> containing all results and error information.
   *
   * @note This method is const - pipeline is immutable during execution.
   * @note Returns empty BatchResult if images vector is empty.
   * @note If pipeline is empty, all results will be errors.
   * @note Thread-safe: multiple threads can call this method concurrently.
   * @note Performance scales with number of available CPU cores.
   * @note fail_fast parameter allows early termination but reduces parallelism.
   */
  BatchResult<Image> applyBatch(const std::vector<Image>& images,
                                 bool fail_fast = false) const;

 private:
  std::vector<std::unique_ptr<IFilter>> filters_;
};

}  // namespace imagefilter::core

#endif  // IMAGEFILTER__CORE__PIPELINE_HPP_
