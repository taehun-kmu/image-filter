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

#include "imagefilter/core/pipeline.hpp"

#include <cstring>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace imagefilter::core {

void Pipeline::addFilter(std::unique_ptr<IFilter> filter) {
  filters_.push_back(std::move(filter));
}

Result<Image> Pipeline::apply(const Image& input) const {
  // Validate input
  if (input.empty()) {
    return Result<Image>(Error(
        ErrorCode::kInvalidArgument,
        "Input image is empty"));
  }

  // Handle empty pipeline
  if (filters_.empty()) {
    return Result<Image>(Error(
        ErrorCode::kInvalidArgument,
        "Pipeline is empty (no filters to apply)"));
  }

  // Create initial copy of input image
  // Since Image is move-only, we need to create a new image and copy data
  auto current_result = Image::Create(input.width(), input.height(), input.channels());
  if (!current_result.has_value()) {
    return Result<Image>(current_result.error());
  }
  Image current = std::move(current_result.value());

  // Copy input data to current image
  std::memcpy(current.data(), input.data(), input.size());

  // Apply filters sequentially
  for (const auto& filter : filters_) {
    auto result = filter->apply(current);
    if (!result.has_value()) {
      // Propagate error immediately
      return result;
    }
    // Move result to current for next iteration
    current = std::move(result.value());
  }

  return Result<Image>(std::move(current));
}

BatchResult<Image> Pipeline::applyBatch(const std::vector<Image>& images,
                                         bool fail_fast) const {
  BatchResult<Image> batch_result;

  // Handle empty input
  if (images.empty()) {
    return batch_result;
  }

  // Pre-allocate results vector
  batch_result.results.reserve(images.size());

  // Initialize results with placeholder errors
  // We'll replace these with actual results as we process
  for (size_t i = 0; i < images.size(); ++i) {
    batch_result.results.push_back(Result<Image>(Error(
        ErrorCode::kOperationFailed,
        "Not yet processed")));
  }

  // Flag to track if we should stop processing (for fail_fast mode)
  bool should_stop = false;

#ifdef _OPENMP
  #pragma omp parallel for schedule(dynamic)
#endif
  for (size_t i = 0; i < images.size(); ++i) {
    // Check fail_fast flag in critical section to avoid race condition
    bool stop_processing = false;
#ifdef _OPENMP
    #pragma omp critical
#endif
    {
      stop_processing = should_stop;
    }

    if (stop_processing) {
      continue;  // Skip this iteration if fail_fast triggered
    }

    // Apply pipeline to this image
    auto result = apply(images[i]);

    // Store result in critical section to avoid race condition
#ifdef _OPENMP
    #pragma omp critical
#endif
    {
      batch_result.results[i] = std::move(result);

      // If fail_fast is enabled and this result is an error, set stop flag
      if (fail_fast && !batch_result.results[i].has_value()) {
        should_stop = true;
      }
    }
  }

  return batch_result;
}

}  // namespace imagefilter::core
