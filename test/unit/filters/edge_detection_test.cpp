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

#include "imagefilter/filters/edge_detection.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// ===== Constructor Tests =====

TEST_CASE("EdgeDetection constructor accepts various thresholds", "[filters][edge_detection]") {
  REQUIRE_NOTHROW(EdgeDetection(0));
  REQUIRE_NOTHROW(EdgeDetection(128));
  REQUIRE_NOTHROW(EdgeDetection(255));
}

// ===== Input Validation Tests =====

TEST_CASE("EdgeDetection on empty input returns error", "[filters][edge_detection]") {
  EdgeDetection edge_detect(128);
  Image empty_image;

  auto result = edge_detect.apply(empty_image);
  REQUIRE_FALSE(result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
}

// ===== Edge Detection Tests =====

TEST_CASE("EdgeDetection on uniform image produces no edges", "[filters][edge_detection]") {
  EdgeDetection edge_detect(128);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Fill with uniform gray (128)
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = 128;
  }

  auto result = edge_detect.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Uniform image has no edges, all pixels should be 0 (black)
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE(output_data[i] == 0);
  }
}

TEST_CASE("EdgeDetection detects horizontal edge", "[filters][edge_detection]") {
  EdgeDetection edge_detect(50);  // Lower threshold for better detection
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create sharp horizontal edge
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (y < 5) ? 0 : 255;
    }
  }

  auto result = edge_detect.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge is detected near y=5
  // Rows near the transition should have white pixels (255)
  bool edge_detected = false;
  for (uint32_t y = 3; y <= 6; ++y) {
    for (uint32_t x = 2; x < 8; ++x) {
      if (output_data[y * output.stride() + x] == 255) {
        edge_detected = true;
        break;
      }
    }
    if (edge_detected) break;
  }
  REQUIRE(edge_detected);
}

TEST_CASE("EdgeDetection detects vertical edge", "[filters][edge_detection]") {
  EdgeDetection edge_detect(50);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create sharp vertical edge
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (x < 5) ? 0 : 255;
    }
  }

  auto result = edge_detect.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that edge is detected near x=5
  bool edge_detected = false;
  for (uint32_t y = 2; y < 8; ++y) {
    for (uint32_t x = 3; x <= 6; ++x) {
      if (output_data[y * output.stride() + x] == 255) {
        edge_detected = true;
        break;
      }
    }
    if (edge_detected) break;
  }
  REQUIRE(edge_detected);
}

TEST_CASE("EdgeDetection detects diagonal edge", "[filters][edge_detection]") {
  EdgeDetection edge_detect(50);
  auto img_result = Image::Create(20, 20, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create diagonal edge
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (x + y < 20) ? 0 : 255;
    }
  }

  auto result = edge_detect.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  const uint8_t* output_data = output.data();

  // Check that diagonal edge is detected
  bool edge_detected = false;
  for (uint32_t y = 5; y < 15; ++y) {
    for (uint32_t x = 5; x < 15; ++x) {
      if (output_data[y * output.stride() + x] == 255) {
        edge_detected = true;
        break;
      }
    }
    if (edge_detected) break;
  }
  REQUIRE(edge_detected);
}

// ===== Threshold Tests =====

TEST_CASE("EdgeDetection threshold affects detection sensitivity", "[filters][edge_detection]") {
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create stronger edge with more gradient variation
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (y < 5) ? 50 : 200;
    }
  }

  EdgeDetection low_threshold(50);
  EdgeDetection high_threshold(250);

  auto result_low = low_threshold.apply(img);
  auto result_high = high_threshold.apply(img);

  REQUIRE(result_low.has_value());
  REQUIRE(result_high.has_value());

  Image output_low = std::move(result_low.value());
  Image output_high = std::move(result_high.value());

  // Count edge pixels
  size_t edges_low = 0;
  size_t edges_high = 0;

  for (size_t i = 0; i < output_low.size(); ++i) {
    if (output_low.data()[i] == 255) edges_low++;
    if (output_high.data()[i] == 255) edges_high++;
  }

  // Lower threshold should detect more or equal edges
  REQUIRE(edges_low >= edges_high);
  // And low threshold should detect at least some edges
  REQUIRE(edges_low > 0);
}

// ===== RGB Processing Tests =====

TEST_CASE("EdgeDetection processes RGB image correctly", "[filters][edge_detection]") {
  EdgeDetection edge_detect(50);
  auto img_result = Image::Create(10, 10, 3);  // RGB
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create edge in RGB image
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      uint32_t offset = y * img.stride() + x * 3;
      if (y < 5) {
        data[offset + 0] = 0;    // Red
        data[offset + 1] = 0;    // Green
        data[offset + 2] = 0;    // Blue
      } else {
        data[offset + 0] = 255;
        data[offset + 1] = 255;
        data[offset + 2] = 255;
      }
    }
  }

  auto result = edge_detect.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Output should be grayscale
  REQUIRE(output.channels() == 1);
  REQUIRE(output.width() == 10);
  REQUIRE(output.height() == 10);

  // Edge should be detected
  const uint8_t* output_data = output.data();
  bool edge_detected = false;
  for (size_t i = 0; i < output.size(); ++i) {
    if (output_data[i] == 255) {
      edge_detected = true;
      break;
    }
  }
  REQUIRE(edge_detected);
}

// ===== Dimension Tests =====

TEST_CASE("EdgeDetection output dimensions match input", "[filters][edge_detection]") {
  EdgeDetection edge_detect(128);
  auto img_result = Image::Create(32, 24, 3);
  REQUIRE(img_result.has_value());

  auto result = edge_detect.apply(img_result.value());
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  REQUIRE(output.width() == 32);
  REQUIRE(output.height() == 24);
  REQUIRE(output.channels() == 1);  // Always grayscale output
}

// ===== Binary Output Tests =====

TEST_CASE("EdgeDetection produces binary output", "[filters][edge_detection]") {
  EdgeDetection edge_detect(100);
  auto img_result = Image::Create(10, 10, 1);
  REQUIRE(img_result.has_value());
  Image img = std::move(img_result.value());

  // Create edge pattern
  uint8_t* data = img.data();
  for (uint32_t y = 0; y < img.height(); ++y) {
    for (uint32_t x = 0; x < img.width(); ++x) {
      data[y * img.stride() + x] = (y < 5) ? 50 : 200;
    }
  }

  auto result = edge_detect.apply(img);
  REQUIRE(result.has_value());
  Image output = std::move(result.value());

  // Verify all output pixels are either 0 or 255 (binary)
  const uint8_t* output_data = output.data();
  for (size_t i = 0; i < output.size(); ++i) {
    REQUIRE((output_data[i] == 0 || output_data[i] == 255));
  }
}
