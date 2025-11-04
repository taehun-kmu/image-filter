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

#ifndef IMAGEFILTER__CORE__IFILTER_HPP_
#define IMAGEFILTER__CORE__IFILTER_HPP_

#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

namespace imagefilter::core {

/**
 * @brief Abstract interface for all image filtering operations.
 *
 * IFilter defines the contract that all concrete filter implementations
 * must follow. Filters are immutable objects that apply transformations
 * to input images and return new images without modifying the original.
 *
 * All filters must:
 * - Be const-correct (apply() is const)
 * - Return new Image instances (non-destructive)
 * - Handle errors through Result<Image> type
 * - Be thread-safe (no mutable state)
 *
 * Example usage:
 * @code
 * class BlurFilter : public IFilter {
 *  public:
 *   explicit BlurFilter(int radius) : radius_(radius) {}
 *
 *   Result<Image> apply(const Image& input) const override {
 *     // Apply blur algorithm and return new image
 *     // ...
 *   }
 *
 *  private:
 *   const int radius_;
 * };
 *
 * // Usage
 * BlurFilter blur(5);
 * Image input = LoadImage("input.png");
 * Result<Image> result = blur.apply(input);
 * if (result.has_value()) {
 *   SaveImage(result.value(), "output.png");
 * }
 * @endcode
 */
class IFilter {
 public:
  /**
   * @brief Virtual destructor for proper cleanup of derived classes.
   */
  virtual ~IFilter() = default;

  /**
   * @brief Apply the filter transformation to an input image.
   *
   * This method applies the filter's specific algorithm to the input image
   * and returns a new image with the transformation applied. The input
   * image is never modified (const reference).
   *
   * Implementations must:
   * - Validate input image dimensions and format
   * - Return appropriate Error if input is invalid
   * - Allocate and return a new Image on success
   * - Be thread-safe (const method with no mutable state)
   *
   * @param input The input image to transform (must be non-empty).
   * @return Result<Image> containing either the transformed image or an Error.
   *
   * @note This method is const to enforce immutability and thread-safety.
   * @note Input image is passed by const reference and must not be modified.
   */
  virtual Result<Image> apply(const Image& input) const = 0;

 protected:
  /**
   * @brief Protected default constructor (interface cannot be instantiated directly).
   */
  IFilter() = default;

  // Allow derived classes to be copied/moved
  IFilter(const IFilter&) = default;
  IFilter& operator=(const IFilter&) = default;
  IFilter(IFilter&&) noexcept = default;
  IFilter& operator=(IFilter&&) noexcept = default;
};

}  // namespace imagefilter::core

#endif  // IMAGEFILTER__CORE__IFILTER_HPP_
