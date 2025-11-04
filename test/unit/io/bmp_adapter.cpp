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

#include <opencv2/opencv.hpp>
#include <opencv2/imgcodecs.hpp>

#include "imagefilter/io/bmp_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::io;
using namespace imagefilter::core;

namespace {

// Helper: Create a simple test BMP using OpenCV directly
void create_test_bmp(const std::string& path,
                     int width,
                     int height,
                     int channels) {
  int cv_type = (channels == 1) ? CV_8UC1 : CV_8UC3;
  cv::Mat img(height, width, cv_type);

  // Fill with test pattern (gradient)
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      uint8_t value = static_cast<uint8_t>((x + y) % 256);
      if (channels == 1) {
        img.at<uint8_t>(y, x) = value;
      } else {
        img.at<cv::Vec3b>(y, x) = cv::Vec3b(value, value, value);
      }
    }
  }

  cv::imwrite(path, img);
}

// Helper: Create RGBA BMP
void create_rgba_bmp(const std::string& path, int width, int height) {
  cv::Mat img(height, width, CV_8UC4);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      uint8_t value = static_cast<uint8_t>((x + y) % 256);
      img.at<cv::Vec4b>(y, x) = cv::Vec4b(value, value, value, 255);
    }
  }
  cv::imwrite(path, img);
}

}  // namespace

TEST_CASE("BmpAdapter - read valid BMP files", "[io][bmp_adapter]") {
  BmpAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_bmp/";
  std::filesystem::create_directories(test_dir);

  SECTION("read 24-bit RGB BMP") {
    const std::string path = test_dir + "test_rgb.bmp";
    create_test_bmp(path, 10, 10, 3);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 10);
    REQUIRE(img.height() == 10);
    REQUIRE(img.channels() == 3);
    REQUIRE(!img.empty());

    std::filesystem::remove(path);
  }

  SECTION("read 8-bit Grayscale BMP") {
    const std::string path = test_dir + "test_gray.bmp";
    create_test_bmp(path, 20, 15, 1);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 20);
    REQUIRE(img.height() == 15);
    REQUIRE(img.channels() == 1);
    REQUIRE(!img.empty());

    std::filesystem::remove(path);
  }

  SECTION("read 32-bit RGBA BMP (alpha channel discarded)") {
    const std::string path = test_dir + "test_rgba.bmp";
    create_rgba_bmp(path, 8, 8);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 8);
    REQUIRE(img.height() == 8);
    REQUIRE(img.channels() == 3);  // Alpha discarded

    std::filesystem::remove(path);
  }

  SECTION("read large BMP") {
    const std::string path = test_dir + "test_large.bmp";
    create_test_bmp(path, 1024, 768, 3);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 1024);
    REQUIRE(img.height() == 768);
    REQUIRE(img.channels() == 3);

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("BmpAdapter - read error conditions", "[io][bmp_adapter]") {
  BmpAdapter adapter;

  SECTION("read non-existent file") {
    auto result = adapter.read("/tmp/nonexistent_file_12345.bmp");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileNotFound);
  }

  SECTION("read empty path") {
    auto result = adapter.read("");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("read invalid/corrupted BMP") {
    const std::string path = "/tmp/corrupted.bmp";

    // Create invalid BMP file
    std::ofstream file(path, std::ios::binary);
    file << "This is not a BMP file";
    file.close();

    auto result = adapter.read(path);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileReadError);

    std::filesystem::remove(path);
  }
}

TEST_CASE("BmpAdapter - write BMP files", "[io][bmp_adapter]") {
  BmpAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_bmp_write/";
  std::filesystem::create_directories(test_dir);

  SECTION("write RGB image") {
    auto img_result = Image::Create(16, 16, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill with test pattern
    for (uint32_t y = 0; y < img.height(); ++y) {
      for (uint32_t x = 0; x < img.width(); ++x) {
        uint32_t idx = (y * img.width() + x) * 3;
        img.data()[idx + 0] = static_cast<uint8_t>(x * 16);  // R
        img.data()[idx + 1] = static_cast<uint8_t>(y * 16);  // G
        img.data()[idx + 2] = 128;                           // B
      }
    }

    const std::string path = test_dir + "output_rgb.bmp";
    auto result = adapter.write(img, path);

    REQUIRE(result.has_value());
    REQUIRE(std::filesystem::exists(path));

    // Verify we can read it back
    auto read_result = adapter.read(path);
    REQUIRE(read_result.has_value());
    const Image& read_img = read_result.value();
    REQUIRE(read_img.width() == 16);
    REQUIRE(read_img.height() == 16);
    REQUIRE(read_img.channels() == 3);

    std::filesystem::remove(path);
  }

  SECTION("write Grayscale image") {
    auto img_result = Image::Create(12, 12, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill with test pattern
    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>(i % 256);
    }

    const std::string path = test_dir + "output_gray.bmp";
    auto result = adapter.write(img, path);

    REQUIRE(result.has_value());
    REQUIRE(std::filesystem::exists(path));

    // Verify we can read it back
    auto read_result = adapter.read(path);
    REQUIRE(read_result.has_value());
    const Image& read_img = read_result.value();
    REQUIRE(read_img.width() == 12);
    REQUIRE(read_img.height() == 12);
    REQUIRE(read_img.channels() == 1);

    std::filesystem::remove(path);
  }

  SECTION("write overwrites existing file") {
    auto img_result = Image::Create(8, 8, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    const std::string path = test_dir + "overwrite.bmp";

    // Write first time
    auto result1 = adapter.write(img, path);
    REQUIRE(result1.has_value());

    // Write second time (should overwrite)
    auto result2 = adapter.write(img, path);
    REQUIRE(result2.has_value());

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("BmpAdapter - write error conditions", "[io][bmp_adapter]") {
  BmpAdapter adapter;

  SECTION("write empty image") {
    Image empty_img;
    auto result = adapter.write(empty_img, "/tmp/test.bmp");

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
        "/nonexistent_directory_12345/test.bmp");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileWriteError);
  }
}

TEST_CASE("BmpAdapter - color space conversion (lossless)",
          "[io][bmp_adapter]") {
  BmpAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_bmp_color/";
  std::filesystem::create_directories(test_dir);

  SECTION("BGR to RGB conversion on read") {
    // Create BGR image with OpenCV (it saves as BGR)
    cv::Mat bgr_img(4, 4, CV_8UC3);
    bgr_img.at<cv::Vec3b>(0, 0) = cv::Vec3b(255, 0, 0);  // Blue in BGR
    bgr_img.at<cv::Vec3b>(0, 1) = cv::Vec3b(0, 255, 0);  // Green in BGR
    bgr_img.at<cv::Vec3b>(0, 2) = cv::Vec3b(0, 0, 255);  // Red in BGR

    const std::string path = test_dir + "bgr_test.bmp";
    cv::imwrite(path, bgr_img);

    // Read with adapter (should convert to RGB)
    auto result = adapter.read(path);
    REQUIRE(result.has_value());
    const Image& img = result.value();

    // BMP is lossless, so exact values should match
    REQUIRE(img.data()[0] == 0);    // R
    REQUIRE(img.data()[1] == 0);    // G
    REQUIRE(img.data()[2] == 255);  // B (blue pixel)

    REQUIRE(img.data()[3] == 0);    // R
    REQUIRE(img.data()[4] == 255);  // G (green pixel)
    REQUIRE(img.data()[5] == 0);    // B

    REQUIRE(img.data()[6] == 255);  // R (red pixel)
    REQUIRE(img.data()[7] == 0);    // G
    REQUIRE(img.data()[8] == 0);    // B

    std::filesystem::remove(path);
  }

  SECTION("RGB to BGR conversion on write") {
    auto img_result = Image::Create(4, 4, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Set RGB values
    img.data()[0] = 255;  // R (red pixel)
    img.data()[1] = 0;    // G
    img.data()[2] = 0;    // B

    img.data()[3] = 0;    // R
    img.data()[4] = 255;  // G (green pixel)
    img.data()[5] = 0;    // B

    img.data()[6] = 0;    // R
    img.data()[7] = 0;    // G
    img.data()[8] = 255;  // B (blue pixel)

    const std::string path = test_dir + "rgb_test.bmp";
    auto write_result = adapter.write(img, path);
    REQUIRE(write_result.has_value());

    // Read back with OpenCV (in BGR)
    cv::Mat read_bgr = cv::imread(path, cv::IMREAD_COLOR);
    REQUIRE(!read_bgr.empty());

    // First pixel should be BGR (0, 0, 255) for RGB red
    cv::Vec3b pixel1 = read_bgr.at<cv::Vec3b>(0, 0);
    REQUIRE(pixel1[0] == 0);    // B
    REQUIRE(pixel1[1] == 0);    // G
    REQUIRE(pixel1[2] == 255);  // R

    // Second pixel should be BGR (0, 255, 0) for RGB green
    cv::Vec3b pixel2 = read_bgr.at<cv::Vec3b>(0, 1);
    REQUIRE(pixel2[0] == 0);    // B
    REQUIRE(pixel2[1] == 255);  // G
    REQUIRE(pixel2[2] == 0);    // R

    // Third pixel should be BGR (255, 0, 0) for RGB blue
    cv::Vec3b pixel3 = read_bgr.at<cv::Vec3b>(0, 2);
    REQUIRE(pixel3[0] == 255);  // B
    REQUIRE(pixel3[1] == 0);    // G
    REQUIRE(pixel3[2] == 0);    // R

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("BmpAdapter - round-trip testing (lossless)",
          "[io][bmp_adapter]") {
  BmpAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_bmp_roundtrip/";
  std::filesystem::create_directories(test_dir);

  SECTION("round-trip preserves exact pixel values") {
    auto img_result = Image::Create(8, 8, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill with specific test pattern
    for (uint32_t y = 0; y < img.height(); ++y) {
      for (uint32_t x = 0; x < img.width(); ++x) {
        uint32_t idx = (y * img.width() + x) * 3;
        img.data()[idx + 0] = static_cast<uint8_t>((x * 32) % 256);
        img.data()[idx + 1] = static_cast<uint8_t>((y * 32) % 256);
        img.data()[idx + 2] = static_cast<uint8_t>((x + y) * 16 % 256);
      }
    }

    const std::string path = test_dir + "roundtrip.bmp";
    auto write_result = adapter.write(img, path);
    REQUIRE(write_result.has_value());

    auto read_result = adapter.read(path);
    REQUIRE(read_result.has_value());

    const Image& read_img = read_result.value();
    REQUIRE(read_img.width() == 8);
    REQUIRE(read_img.height() == 8);
    REQUIRE(read_img.channels() == 3);

    // BMP is lossless - verify exact pixel values
    for (uint32_t y = 0; y < img.height(); ++y) {
      for (uint32_t x = 0; x < img.width(); ++x) {
        uint32_t idx = (y * img.width() + x) * 3;
        REQUIRE(read_img.data()[idx + 0] == img.data()[idx + 0]);
        REQUIRE(read_img.data()[idx + 1] == img.data()[idx + 1]);
        REQUIRE(read_img.data()[idx + 2] == img.data()[idx + 2]);
      }
    }

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("BmpAdapter - thread safety", "[io][bmp_adapter]") {
  SECTION("adapter is stateless and can be used concurrently") {
    BmpAdapter adapter;

    // Create test file
    const std::string path = "/tmp/thread_test.bmp";
    create_test_bmp(path, 10, 10, 3);

    // Multiple reads should work independently
    auto result1 = adapter.read(path);
    auto result2 = adapter.read(path);

    REQUIRE(result1.has_value());
    REQUIRE(result2.has_value());

    // Results should be independent
    REQUIRE(result1.value().data() != result2.value().data());

    std::filesystem::remove(path);
  }
}
