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

#include "imagefilter/filters/closing.hpp"
#include "imagefilter/filters/erosion.hpp"
#include "imagefilter/filters/dilation.hpp"

namespace imagefilter::filters {

Closing::Closing(int kernel_size, Shape shape) noexcept
    : kernel_size_(kernel_size), shape_(shape) {}

core::Result<core::Image> Closing::apply(const core::Image& input) const {
  // Convert Closing::Shape to Dilation::Shape
  Dilation::Shape dilation_shape;
  switch (shape_) {
    case Shape::Rect:
      dilation_shape = Dilation::Shape::Rect;
      break;
    case Shape::Circle:
      dilation_shape = Dilation::Shape::Circle;
      break;
    case Shape::Cross:
      dilation_shape = Dilation::Shape::Cross;
      break;
  }

  // Convert Closing::Shape to Erosion::Shape
  Erosion::Shape erosion_shape;
  switch (shape_) {
    case Shape::Rect:
      erosion_shape = Erosion::Shape::Rect;
      break;
    case Shape::Circle:
      erosion_shape = Erosion::Shape::Circle;
      break;
    case Shape::Cross:
      erosion_shape = Erosion::Shape::Cross;
      break;
  }

  // Step 1: Apply dilation
  Dilation dilation(kernel_size_, dilation_shape);
  auto dilated_result = dilation.apply(input);
  if (!dilated_result.has_value()) {
    return core::Result<core::Image>(dilated_result.error());
  }

  // Step 2: Apply erosion to dilated image
  Erosion erosion(kernel_size_, erosion_shape);
  auto eroded_result = erosion.apply(dilated_result.value());
  if (!eroded_result.has_value()) {
    return core::Result<core::Image>(eroded_result.error());
  }

  // Return final result (move semantics)
  return core::Result<core::Image>(std::move(eroded_result.value()));
}

}  // namespace imagefilter::filters
