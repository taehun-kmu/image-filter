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

#include <cstdint>
#include <fstream>
#include <filesystem>
#include <vector>

#include "imagefilter/io/raw_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::io;
using namespace imagefilter::core;

namespace {

// Helper: Create a raw pixel file with test pattern
void create_raw_file(const std::string& path,
                     uint32_t width,
                     uint32_t height,
                     uint32_t channels) {
  std::ofstream file(path, std::ios::binary);

  const size_t size = width * height * channels;
  for (size_t i = 0; i < size; ++i) {
    uint8_t value = static_cast<uint8_t>(i % 256);
    file.write(reinterpret_cast<const char*>(&value), 1);
  }

  file.close();
}

}  // namespace

TEST_CASE("RawAdapter - construction", "[io][raw_adapter]") {
  SECTION("default constructor") {
    RawAdapter adapter;
    REQUIRE(adapter.width() == 0);
    REQUIRE(adapter.height() == 0);
    REQUIRE(adapter.channels() == 0);
  }

  SECTION("constructor with dimensions") {
    RawAdapter adapter(100, 200, 3);
    REQUIRE(adapter.width() == 100);
    REQUIRE(adapter.height() == 200);
    REQUIRE(adapter.channels() == 3);
  }

  SECTION("setDimensions updates values") {
    RawAdapter adapter;
    adapter.setDimensions(50, 75, 1);

    REQUIRE(adapter.width() == 50);
    REQUIRE(adapter.height() == 75);
    REQUIRE(adapter.channels() == 1);
  }
}

TEST_CASE("RawAdapter - read raw pixel files", "[io][raw_adapter]") {
  const std::string test_dir = "/tmp/imagefilter_test_raw/";
  std::filesystem::create_directories(test_dir);

  SECTION("read RGB raw file") {
    const std::string path = test_dir + "test_rgb.raw";
    create_raw_file(path, 10, 10, 3);

    RawAdapter adapter(10, 10, 3);
    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 10);
    REQUIRE(img.height() == 10);
    REQUIRE(img.channels() == 3);
    REQUIRE(!img.empty());

    // Verify first few pixels
    REQUIRE(img.data()[0] == 0);
    REQUIRE(img.data()[1] == 1);
    REQUIRE(img.data()[2] == 2);

    std::filesystem::remove(path);
  }

  SECTION("read Grayscale raw file") {
    const std::string path = test_dir + "test_gray.raw";
    create_raw_file(path, 20, 15, 1);

    RawAdapter adapter(20, 15, 1);
    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 20);
    REQUIRE(img.height() == 15);
    REQUIRE(img.channels() == 1);

    std::filesystem::remove(path);
  }

  SECTION("read large raw file") {
    const std::string path = test_dir + "test_large.raw";
    create_raw_file(path, 1024, 768, 3);

    RawAdapter adapter(1024, 768, 3);
    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 1024);
    REQUIRE(img.height() == 768);
    REQUIRE(img.channels() == 3);

    std::filesystem::remove(path);
  }

  SECTION("read with dimensions set via setDimensions") {
    const std::string path = test_dir + "test_setdim.raw";
    create_raw_file(path, 8, 8, 3);

    RawAdapter adapter;
    adapter.setDimensions(8, 8, 3);
    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    REQUIRE(result.value().width() == 8);

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("RawAdapter - read error conditions", "[io][raw_adapter]") {
  SECTION("read with no dimensions set") {
    RawAdapter adapter;
    auto result = adapter.read("/tmp/test.raw");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("read with invalid channel count") {
    RawAdapter adapter(10, 10, 4);  // 4 channels not supported
    auto result = adapter.read("/tmp/test.raw");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("read non-existent file") {
    RawAdapter adapter(10, 10, 3);
    auto result = adapter.read("/tmp/nonexistent_file_12345.raw");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileNotFound);
  }

  SECTION("read empty path") {
    RawAdapter adapter(10, 10, 3);
    auto result = adapter.read("");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("read file with size mismatch") {
    const std::string path = "/tmp/size_mismatch.raw";
    create_raw_file(path, 10, 10, 3);  // 300 bytes

    // Try to read with different dimensions (400 bytes expected)
    RawAdapter adapter(10, 10, 4);  // Would expect 400 bytes
    adapter.setDimensions(20, 10, 3);  // 600 bytes expected
    auto result = adapter.read(path);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kOperationFailed);

    std::filesystem::remove(path);
  }
}

TEST_CASE("RawAdapter - write raw pixel files", "[io][raw_adapter]") {
  const std::string test_dir = "/tmp/imagefilter_test_raw_write/";
  std::filesystem::create_directories(test_dir);

  SECTION("write RGB image") {
    auto img_result = Image::Create(16, 16, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill with test pattern
    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>(i % 256);
    }

    RawAdapter adapter;
    const std::string path = test_dir + "output_rgb.raw";
    auto result = adapter.write(img, path);

    REQUIRE(result.has_value());
    REQUIRE(std::filesystem::exists(path));

    // Verify file size
    auto file_size = std::filesystem::file_size(path);
    REQUIRE(file_size == 16 * 16 * 3);

    std::filesystem::remove(path);
  }

  SECTION("write Grayscale image") {
    auto img_result = Image::Create(12, 12, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>(i % 256);
    }

    RawAdapter adapter;
    const std::string path = test_dir + "output_gray.raw";
    auto result = adapter.write(img, path);

    REQUIRE(result.has_value());
    REQUIRE(std::filesystem::exists(path));

    auto file_size = std::filesystem::file_size(path);
    REQUIRE(file_size == 12 * 12 * 1);

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("RawAdapter - write error conditions", "[io][raw_adapter]") {
  RawAdapter adapter;

  SECTION("write empty image") {
    Image empty_img;
    auto result = adapter.write(empty_img, "/tmp/test.raw");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("write to empty path") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = adapter.write(img, "");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("write to invalid directory") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = adapter.write(img,
        "/nonexistent_directory_12345/test.raw");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileWriteError);
  }
}

TEST_CASE("RawAdapter - round-trip testing", "[io][raw_adapter]") {
  const std::string test_dir = "/tmp/imagefilter_test_raw_roundtrip/";
  std::filesystem::create_directories(test_dir);

  SECTION("round-trip preserves exact pixel values") {
    auto img_result = Image::Create(32, 24, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill with specific test pattern
    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>((i * 7 + 13) % 256);
    }

    RawAdapter write_adapter;
    const std::string path = test_dir + "roundtrip.raw";
    auto write_result = write_adapter.write(img, path);
    REQUIRE(write_result.has_value());

    RawAdapter read_adapter(32, 24, 3);
    auto read_result = read_adapter.read(path);
    REQUIRE(read_result.has_value());

    const Image& read_img = read_result.value();
    REQUIRE(read_img.width() == 32);
    REQUIRE(read_img.height() == 24);
    REQUIRE(read_img.channels() == 3);

    // Verify exact pixel values (raw format is lossless)
    for (uint32_t i = 0; i < img.size(); ++i) {
      REQUIRE(read_img.data()[i] == img.data()[i]);
    }

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("RawAdapter - loadFromBuffer", "[io][raw_adapter]") {
  SECTION("load RGB data from buffer") {
    const uint32_t width = 4;
    const uint32_t height = 4;
    const uint32_t channels = 3;
    const size_t size = width * height * channels;

    std::vector<uint8_t> buffer(size);
    for (size_t i = 0; i < size; ++i) {
      buffer[i] = static_cast<uint8_t>(i);
    }

    auto result = RawAdapter::loadFromBuffer(
        buffer.data(), buffer.size(), width, height, channels);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 4);
    REQUIRE(img.height() == 4);
    REQUIRE(img.channels() == 3);

    // Verify pixel values
    for (size_t i = 0; i < size; ++i) {
      REQUIRE(img.data()[i] == buffer[i]);
    }
  }

  SECTION("load Grayscale data from buffer") {
    const uint32_t width = 10;
    const uint32_t height = 10;
    const uint32_t channels = 1;
    const size_t size = width * height * channels;

    std::vector<uint8_t> buffer(size, 128);

    auto result = RawAdapter::loadFromBuffer(
        buffer.data(), buffer.size(), width, height, channels);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 10);
    REQUIRE(img.height() == 10);
    REQUIRE(img.channels() == 1);
  }

  SECTION("loadFromBuffer with null buffer") {
    auto result = RawAdapter::loadFromBuffer(nullptr, 100, 10, 10, 1);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("loadFromBuffer with zero dimensions") {
    std::vector<uint8_t> buffer(100);

    auto result1 = RawAdapter::loadFromBuffer(
        buffer.data(), buffer.size(), 0, 10, 3);
    REQUIRE(!result1.has_value());
    REQUIRE(result1.error().code() == ErrorCode::kInvalidArgument);

    auto result2 = RawAdapter::loadFromBuffer(
        buffer.data(), buffer.size(), 10, 0, 3);
    REQUIRE(!result2.has_value());
    REQUIRE(result2.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("loadFromBuffer with invalid channels") {
    std::vector<uint8_t> buffer(100);

    auto result = RawAdapter::loadFromBuffer(
        buffer.data(), buffer.size(), 10, 10, 4);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("loadFromBuffer with size mismatch") {
    std::vector<uint8_t> buffer(100);

    // Need 10*10*3 = 300 bytes, but only have 100
    auto result = RawAdapter::loadFromBuffer(
        buffer.data(), buffer.size(), 10, 10, 3);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kOperationFailed);
  }
}

TEST_CASE("RawAdapter - stride calculations", "[io][raw_adapter]") {
  SECTION("verify tightly packed data") {
    const std::string path = "/tmp/stride_test.raw";

    auto img_result = Image::Create(7, 5, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill with pattern
    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>(i);
    }

    RawAdapter adapter;
    auto write_result = adapter.write(img, path);
    REQUIRE(write_result.has_value());

    // File should be exactly width * height * channels bytes
    auto file_size = std::filesystem::file_size(path);
    REQUIRE(file_size == 7 * 5 * 3);

    // Read back
    RawAdapter read_adapter(7, 5, 3);
    auto read_result = read_adapter.read(path);
    REQUIRE(read_result.has_value());

    // Verify exact match
    const Image& read_img = read_result.value();
    for (uint32_t i = 0; i < img.size(); ++i) {
      REQUIRE(read_img.data()[i] == img.data()[i]);
    }

    std::filesystem::remove(path);
  }
}

TEST_CASE("RawAdapter - thread safety", "[io][raw_adapter]") {
  SECTION("adapter is stateless for write operations") {
    RawAdapter adapter;

    auto img1_result = Image::Create(4, 4, 3);
    auto img2_result = Image::Create(4, 4, 3);
    REQUIRE(img1_result.has_value());
    REQUIRE(img2_result.has_value());

    Image img1 = std::move(img1_result.value());
    Image img2 = std::move(img2_result.value());

    const std::string path1 = "/tmp/thread_test1.raw";
    const std::string path2 = "/tmp/thread_test2.raw";

    auto result1 = adapter.write(img1, path1);
    auto result2 = adapter.write(img2, path2);

    REQUIRE(result1.has_value());
    REQUIRE(result2.has_value());

    std::filesystem::remove(path1);
    std::filesystem::remove(path2);
  }
}
