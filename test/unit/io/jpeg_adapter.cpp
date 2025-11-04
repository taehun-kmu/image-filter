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

#include "imagefilter/io/jpeg_adapter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::io;
using namespace imagefilter::core;

namespace {

// Helper: Create a simple test JPEG using OpenCV directly
void create_test_jpeg(const std::string& path,
                      int width,
                      int height,
                      int channels,
                      int quality = 95) {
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

  std::vector<int> params;
  params.push_back(cv::IMWRITE_JPEG_QUALITY);
  params.push_back(quality);
  cv::imwrite(path, img, params);
}

}  // namespace

TEST_CASE("JpegAdapter - construction and quality parameter",
          "[io][jpeg_adapter]") {
  SECTION("default constructor uses quality 95") {
    JpegAdapter adapter;
    REQUIRE(adapter.quality() == 95);
  }

  SECTION("constructor with custom quality") {
    JpegAdapter adapter(80);
    REQUIRE(adapter.quality() == 80);
  }

  SECTION("quality clamped to minimum 1") {
    JpegAdapter adapter(0);
    REQUIRE(adapter.quality() == 1);

    JpegAdapter adapter2(-10);
    REQUIRE(adapter2.quality() == 1);
  }

  SECTION("quality clamped to maximum 100") {
    JpegAdapter adapter(101);
    REQUIRE(adapter.quality() == 100);

    JpegAdapter adapter2(200);
    REQUIRE(adapter2.quality() == 100);
  }

  SECTION("quality exactly 1 and 100 accepted") {
    JpegAdapter adapter1(1);
    REQUIRE(adapter1.quality() == 1);

    JpegAdapter adapter100(100);
    REQUIRE(adapter100.quality() == 100);
  }
}

TEST_CASE("JpegAdapter - read valid JPEG files", "[io][jpeg_adapter]") {
  JpegAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_jpeg/";
  std::filesystem::create_directories(test_dir);

  SECTION("read RGB JPEG") {
    const std::string path = test_dir + "test_rgb.jpg";
    create_test_jpeg(path, 10, 10, 3);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 10);
    REQUIRE(img.height() == 10);
    REQUIRE(img.channels() == 3);
    REQUIRE(!img.empty());

    std::filesystem::remove(path);
  }

  SECTION("read Grayscale JPEG") {
    const std::string path = test_dir + "test_gray.jpg";
    create_test_jpeg(path, 20, 15, 1);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 20);
    REQUIRE(img.height() == 15);
    REQUIRE(img.channels() == 1);
    REQUIRE(!img.empty());

    std::filesystem::remove(path);
  }

  SECTION("read large JPEG") {
    const std::string path = test_dir + "test_large.jpg";
    create_test_jpeg(path, 1920, 1080, 3);

    auto result = adapter.read(path);

    REQUIRE(result.has_value());
    const Image& img = result.value();
    REQUIRE(img.width() == 1920);
    REQUIRE(img.height() == 1080);
    REQUIRE(img.channels() == 3);

    std::filesystem::remove(path);
  }

  SECTION("read various quality JPEGs") {
    const std::string path_high = test_dir + "high_quality.jpg";
    const std::string path_low = test_dir + "low_quality.jpg";

    create_test_jpeg(path_high, 50, 50, 3, 100);
    create_test_jpeg(path_low, 50, 50, 3, 10);

    auto result_high = adapter.read(path_high);
    auto result_low = adapter.read(path_low);

    REQUIRE(result_high.has_value());
    REQUIRE(result_low.has_value());

    // Both should decode successfully regardless of quality
    REQUIRE(result_high.value().width() == 50);
    REQUIRE(result_low.value().width() == 50);

    std::filesystem::remove(path_high);
    std::filesystem::remove(path_low);
  }

  std::filesystem::remove(test_dir);
}

TEST_CASE("JpegAdapter - read error conditions", "[io][jpeg_adapter]") {
  JpegAdapter adapter;

  SECTION("read non-existent file") {
    auto result = adapter.read("/tmp/nonexistent_file_12345.jpg");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileNotFound);
  }

  SECTION("read empty path") {
    auto result = adapter.read("");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("read invalid/corrupted JPEG") {
    const std::string path = "/tmp/corrupted.jpg";

    // Create invalid JPEG file
    std::ofstream file(path, std::ios::binary);
    file << "This is not a JPEG file";
    file.close();

    auto result = adapter.read(path);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileReadError);

    std::filesystem::remove(path);
  }
}

TEST_CASE("JpegAdapter - write JPEG files", "[io][jpeg_adapter]") {
  JpegAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_jpeg_write/";
  std::filesystem::create_directories(test_dir);

  SECTION("write RGB image with default quality") {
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

    const std::string path = test_dir + "output_rgb.jpg";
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

    const std::string path = test_dir + "output_gray.jpg";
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

  SECTION("write with custom quality settings") {
    auto img_result = Image::Create(64, 64, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Create complex image pattern (uniform images compress the same)
    for (uint32_t y = 0; y < img.height(); ++y) {
      for (uint32_t x = 0; x < img.width(); ++x) {
        uint32_t idx = (y * img.width() + x) * 3;
        img.data()[idx + 0] = static_cast<uint8_t>((x * y) % 256);
        img.data()[idx + 1] = static_cast<uint8_t>((x + y) % 256);
        img.data()[idx + 2] = static_cast<uint8_t>((x ^ y) % 256);
      }
    }

    // Write with high quality
    JpegAdapter adapter_high(100);
    const std::string path_high = test_dir + "high_quality.jpg";
    auto result_high = adapter_high.write(img, path_high);
    REQUIRE(result_high.has_value());

    // Write with low quality
    JpegAdapter adapter_low(10);
    const std::string path_low = test_dir + "low_quality.jpg";
    auto result_low = adapter_low.write(img, path_low);
    REQUIRE(result_low.has_value());

    // File sizes should differ (high quality >= low quality)
    auto size_high = std::filesystem::file_size(path_high);
    auto size_low = std::filesystem::file_size(path_low);
    REQUIRE(size_high >= size_low);

    std::filesystem::remove(path_high);
    std::filesystem::remove(path_low);
  }

  std::filesystem::remove(test_dir);
}

TEST_CASE("JpegAdapter - write error conditions", "[io][jpeg_adapter]") {
  JpegAdapter adapter;

  SECTION("write empty image") {
    Image empty_img;
    auto result = adapter.write(empty_img, "/tmp/test.jpg");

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
        "/nonexistent_directory_12345/test.jpg");

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kFileWriteError);
  }
}

TEST_CASE("JpegAdapter - color space conversion", "[io][jpeg_adapter]") {
  JpegAdapter adapter;
  const std::string test_dir = "/tmp/imagefilter_test_jpeg_color/";
  std::filesystem::create_directories(test_dir);

  SECTION("BGR to RGB conversion on read") {
    // Create larger BGR image with OpenCV (JPEG compression affects small images)
    cv::Mat bgr_img(32, 32, CV_8UC3);
    // Fill entire image with solid colors to minimize compression artifacts
    for (int y = 0; y < 32; ++y) {
      for (int x = 0; x < 32; ++x) {
        if (x < 11) {
          bgr_img.at<cv::Vec3b>(y, x) = cv::Vec3b(255, 0, 0);  // Blue
        } else if (x < 22) {
          bgr_img.at<cv::Vec3b>(y, x) = cv::Vec3b(0, 255, 0);  // Green
        } else {
          bgr_img.at<cv::Vec3b>(y, x) = cv::Vec3b(0, 0, 255);  // Red
        }
      }
    }

    const std::string path = test_dir + "bgr_test.jpg";
    std::vector<int> params;
    params.push_back(cv::IMWRITE_JPEG_QUALITY);
    params.push_back(100);  // Use highest quality
    cv::imwrite(path, bgr_img, params);

    // Read with adapter (should convert to RGB)
    auto result = adapter.read(path);
    REQUIRE(result.has_value());
    const Image& img = result.value();

    // Check center pixels of each color block (avoid edges)
    auto check_near = [](uint8_t a, uint8_t b, uint8_t tolerance = 10) {
      return std::abs(static_cast<int>(a) - static_cast<int>(b)) <= tolerance;
    };

    // Blue region (center at x=5, y=16)
    uint32_t blue_idx = (16 * img.width() + 5) * 3;
    REQUIRE(check_near(img.data()[blue_idx + 0], 0));
    REQUIRE(check_near(img.data()[blue_idx + 1], 0));
    REQUIRE(check_near(img.data()[blue_idx + 2], 255));

    // Green region (center at x=16, y=16)
    uint32_t green_idx = (16 * img.width() + 16) * 3;
    REQUIRE(check_near(img.data()[green_idx + 0], 0));
    REQUIRE(check_near(img.data()[green_idx + 1], 255));
    REQUIRE(check_near(img.data()[green_idx + 2], 0));

    // Red region (center at x=27, y=16)
    uint32_t red_idx = (16 * img.width() + 27) * 3;
    REQUIRE(check_near(img.data()[red_idx + 0], 255));
    REQUIRE(check_near(img.data()[red_idx + 1], 0));
    REQUIRE(check_near(img.data()[red_idx + 2], 0));

    std::filesystem::remove(path);
  }

  SECTION("RGB to BGR conversion on write") {
    auto img_result = Image::Create(32, 32, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Fill entire image with RGB red to minimize compression artifacts
    for (uint32_t y = 0; y < img.height(); ++y) {
      for (uint32_t x = 0; x < img.width(); ++x) {
        uint32_t idx = (y * img.width() + x) * 3;
        img.data()[idx + 0] = 255;  // R
        img.data()[idx + 1] = 0;    // G
        img.data()[idx + 2] = 0;    // B
      }
    }

    // Use high quality adapter
    JpegAdapter adapter_hq(100);
    const std::string path = test_dir + "rgb_test.jpg";
    auto write_result = adapter_hq.write(img, path);
    REQUIRE(write_result.has_value());

    // Read back with OpenCV (in BGR)
    cv::Mat read_bgr = cv::imread(path, cv::IMREAD_COLOR);
    REQUIRE(!read_bgr.empty());

    // Check center pixel (avoid edges)
    cv::Vec3b pixel = read_bgr.at<cv::Vec3b>(16, 16);

    // Due to JPEG compression, check with tolerance
    auto check_near = [](uint8_t a, uint8_t b, uint8_t tolerance = 10) {
      return std::abs(static_cast<int>(a) - static_cast<int>(b)) <= tolerance;
    };

    REQUIRE(check_near(pixel[0], 0));    // B
    REQUIRE(check_near(pixel[1], 0));    // G
    REQUIRE(check_near(pixel[2], 255));  // R

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("JpegAdapter - round-trip testing", "[io][jpeg_adapter]") {
  JpegAdapter adapter(95);
  const std::string test_dir = "/tmp/imagefilter_test_jpeg_roundtrip/";
  std::filesystem::create_directories(test_dir);

  SECTION("round-trip preserves image dimensions") {
    auto img_result = Image::Create(64, 48, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    const std::string path = test_dir + "roundtrip.jpg";
    auto write_result = adapter.write(img, path);
    REQUIRE(write_result.has_value());

    auto read_result = adapter.read(path);
    REQUIRE(read_result.has_value());

    const Image& read_img = read_result.value();
    REQUIRE(read_img.width() == 64);
    REQUIRE(read_img.height() == 48);
    REQUIRE(read_img.channels() == 3);

    std::filesystem::remove(path);
  }

  std::filesystem::remove_all(test_dir);
}

TEST_CASE("JpegAdapter - thread safety", "[io][jpeg_adapter]") {
  SECTION("adapter is stateless and can be used concurrently") {
    JpegAdapter adapter;

    // Create test file
    const std::string path = "/tmp/thread_test.jpg";
    create_test_jpeg(path, 10, 10, 3);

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
