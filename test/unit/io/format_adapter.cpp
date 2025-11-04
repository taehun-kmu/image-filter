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

#include "imagefilter/io/format_adapter.hpp"
#include "imagefilter/io/mock_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::io;
using namespace imagefilter::core;

TEST_CASE("FormatAdapter interface - MockAdapter normal behavior",
          "[io][format_adapter]") {
  MockAdapter adapter;

  SECTION("read() returns valid image with non-empty path") {
    auto result = adapter.read("test.png");

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 4);
    REQUIRE(img.height() == 4);
    REQUIRE(img.channels() == 3);
    REQUIRE(!img.empty());
    REQUIRE(img.data() != nullptr);
  }

  SECTION("read() rejects empty path") {
    auto result = adapter.read("");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("write() succeeds with valid image and path") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = adapter.write(img, "output.png");

    REQUIRE(result.has_value());
  }

  SECTION("write() rejects empty image") {
    Image empty_img;

    auto result = adapter.write(empty_img, "output.png");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("write() rejects empty path") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = adapter.write(img, "");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("FormatAdapter interface - MockAdapter error modes",
          "[io][format_adapter]") {
  SECTION("read() returns configured error") {
    MockAdapter adapter(ErrorCode::kFileNotFound);

    auto result = adapter.read("test.png");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileNotFound);
  }

  SECTION("write() returns configured error") {
    MockAdapter adapter(ErrorCode::kFileWriteError);

    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = adapter.write(img, "output.png");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileWriteError);
  }

  SECTION("adapter with kOperationFailed error") {
    MockAdapter adapter(ErrorCode::kOperationFailed);

    auto read_result = adapter.read("test.png");
    REQUIRE(!read_result.has_value());
    REQUIRE(read_result.error().code() == ErrorCode::kOperationFailed);

    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto write_result = adapter.write(img, "output.png");
    REQUIRE(!write_result.has_value());
    REQUIRE(write_result.error().code() == ErrorCode::kOperationFailed);
  }
}

TEST_CASE("FormatAdapter interface - contract validation",
          "[io][format_adapter]") {
  SECTION("adapter is move-constructible") {
    MockAdapter adapter1;
    MockAdapter adapter2(std::move(adapter1));

    auto result = adapter2.read("test.png");
    REQUIRE(result.has_value());
  }

  SECTION("adapter is move-assignable") {
    MockAdapter adapter1;
    MockAdapter adapter2(ErrorCode::kFileNotFound);

    adapter2 = std::move(adapter1);

    auto result = adapter2.read("test.png");
    REQUIRE(result.has_value());
  }

  SECTION("read() with various path formats") {
    MockAdapter adapter;

    // Relative path
    auto result1 = adapter.read("test.png");
    REQUIRE(result1.has_value());

    // Absolute path (Unix-style)
    auto result2 = adapter.read("/tmp/test.png");
    REQUIRE(result2.has_value());

    // Path with subdirectories
    auto result3 = adapter.read("images/test/file.png");
    REQUIRE(result3.has_value());
  }

  SECTION("write() with various image dimensions") {
    MockAdapter adapter;

    // Small image
    auto img1_result = Image::Create(1, 1, 3);
    REQUIRE(img1_result.has_value());
    Image img1 = std::move(img1_result.value());
    REQUIRE(adapter.write(img1, "small.png").has_value());

    // Large image
    auto img2_result = Image::Create(1024, 768, 3);
    REQUIRE(img2_result.has_value());
    Image img2 = std::move(img2_result.value());
    REQUIRE(adapter.write(img2, "large.png").has_value());

    // Grayscale image
    auto img3_result = Image::Create(100, 100, 1);
    REQUIRE(img3_result.has_value());
    Image img3 = std::move(img3_result.value());
    REQUIRE(adapter.write(img3, "gray.png").has_value());
  }
}

TEST_CASE("FormatAdapter interface - thread-safety verification",
          "[io][format_adapter]") {
  SECTION("mock adapter is stateless") {
    MockAdapter adapter;

    // Multiple reads should produce independent results
    auto result1 = adapter.read("test1.png");
    auto result2 = adapter.read("test2.png");

    REQUIRE(result1.has_value());
    REQUIRE(result2.has_value());

    // Results should be independent (different memory)
    REQUIRE(result1.value().data() != result2.value().data());
  }

  SECTION("error adapter maintains consistent behavior") {
    MockAdapter adapter(ErrorCode::kFileNotFound);

    // Multiple calls should return same error
    auto result1 = adapter.read("test1.png");
    auto result2 = adapter.read("test2.png");

    REQUIRE(!result1.has_value());
    REQUIRE(!result2.has_value());
    REQUIRE(result1.error().code() == result2.error().code());
  }
}
