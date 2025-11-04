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
#include <cmath>

#include "imagefilter/io/color_converter.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::io;
using namespace imagefilter::core;

TEST_CASE("ColorConverter - rgbToBgr", "[io][color_converter]") {
  SECTION("convert RGB to BGR") {
    auto img_result = Image::Create(2, 2, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Set RGB values: Red, Green, Blue, White
    img.data()[0] = 255; img.data()[1] = 0;   img.data()[2] = 0;    // Red
    img.data()[3] = 0;   img.data()[4] = 255; img.data()[5] = 0;    // Green
    img.data()[6] = 0;   img.data()[7] = 0;   img.data()[8] = 255;  // Blue
    img.data()[9] = 255; img.data()[10] = 255; img.data()[11] = 255; // White

    auto result = ColorConverter::rgbToBgr(img);

    REQUIRE(result.has_value());
    const Image& bgr = result.value();
    REQUIRE(bgr.width() == 2);
    REQUIRE(bgr.height() == 2);
    REQUIRE(bgr.channels() == 3);

    // Check BGR values (R and B swapped)
    REQUIRE(bgr.data()[0] == 0);   REQUIRE(bgr.data()[1] == 0);
    REQUIRE(bgr.data()[2] == 255); // Red -> BGR
    REQUIRE(bgr.data()[3] == 0);   REQUIRE(bgr.data()[4] == 255);
    REQUIRE(bgr.data()[5] == 0);   // Green -> BGR
    REQUIRE(bgr.data()[6] == 255); REQUIRE(bgr.data()[7] == 0);
    REQUIRE(bgr.data()[8] == 0);   // Blue -> BGR
    REQUIRE(bgr.data()[9] == 255); REQUIRE(bgr.data()[10] == 255);
    REQUIRE(bgr.data()[11] == 255); // White -> BGR
  }

  SECTION("reject empty image") {
    Image empty_img;
    auto result = ColorConverter::rgbToBgr(empty_img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("reject non-3-channel image") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = ColorConverter::rgbToBgr(img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("ColorConverter - bgrToRgb", "[io][color_converter]") {
  SECTION("convert BGR to RGB (symmetric with rgbToBgr)") {
    auto img_result = Image::Create(2, 2, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Set BGR values
    img.data()[0] = 255; img.data()[1] = 0;   img.data()[2] = 0;   // Blue
    img.data()[3] = 0;   img.data()[4] = 255; img.data()[5] = 0;   // Green
    img.data()[6] = 0;   img.data()[7] = 0;   img.data()[8] = 255; // Red

    auto result = ColorConverter::bgrToRgb(img);

    REQUIRE(result.has_value());
    const Image& rgb = result.value();

    // Check RGB values (R and B swapped)
    REQUIRE(rgb.data()[0] == 0);   REQUIRE(rgb.data()[1] == 0);
    REQUIRE(rgb.data()[2] == 255); // Blue -> RGB
    REQUIRE(rgb.data()[3] == 0);   REQUIRE(rgb.data()[4] == 255);
    REQUIRE(rgb.data()[5] == 0);   // Green -> RGB
    REQUIRE(rgb.data()[6] == 255); REQUIRE(rgb.data()[7] == 0);
    REQUIRE(rgb.data()[8] == 0);   // Red -> RGB
  }
}

TEST_CASE("ColorConverter - rgbToGrayscale", "[io][color_converter]") {
  SECTION("convert RGB to Grayscale with standard weights") {
    auto img_result = Image::Create(3, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Pure red
    img.data()[0] = 255; img.data()[1] = 0;   img.data()[2] = 0;
    // Pure green
    img.data()[3] = 0;   img.data()[4] = 255; img.data()[5] = 0;
    // Pure blue
    img.data()[6] = 0;   img.data()[7] = 0;   img.data()[8] = 255;

    auto result = ColorConverter::rgbToGrayscale(img);

    REQUIRE(result.has_value());
    const Image& gray = result.value();
    REQUIRE(gray.width() == 3);
    REQUIRE(gray.height() == 1);
    REQUIRE(gray.channels() == 1);

    // Check grayscale values (0.299*R + 0.587*G + 0.114*B)
    // Red: 0.299*255 = 76.245 ≈ 76
    REQUIRE(gray.data()[0] == 76);
    // Green: 0.587*255 = 149.685 ≈ 150
    REQUIRE(gray.data()[1] == 150);
    // Blue: 0.114*255 = 29.07 ≈ 29
    REQUIRE(gray.data()[2] == 29);
  }

  SECTION("convert white RGB to white grayscale") {
    auto img_result = Image::Create(1, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    img.data()[0] = 255; img.data()[1] = 255; img.data()[2] = 255;

    auto result = ColorConverter::rgbToGrayscale(img);

    REQUIRE(result.has_value());
    // 0.299*255 + 0.587*255 + 0.114*255 = 255
    REQUIRE(result.value().data()[0] == 255);
  }

  SECTION("convert black RGB to black grayscale") {
    auto img_result = Image::Create(1, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    img.data()[0] = 0; img.data()[1] = 0; img.data()[2] = 0;

    auto result = ColorConverter::rgbToGrayscale(img);

    REQUIRE(result.has_value());
    REQUIRE(result.value().data()[0] == 0);
  }

  SECTION("reject empty image") {
    Image empty_img;
    auto result = ColorConverter::rgbToGrayscale(empty_img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("reject non-3-channel image") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = ColorConverter::rgbToGrayscale(img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("ColorConverter - grayscaleToRgb", "[io][color_converter]") {
  SECTION("convert Grayscale to RGB") {
    auto img_result = Image::Create(3, 1, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    img.data()[0] = 0;
    img.data()[1] = 128;
    img.data()[2] = 255;

    auto result = ColorConverter::grayscaleToRgb(img);

    REQUIRE(result.has_value());
    const Image& rgb = result.value();
    REQUIRE(rgb.width() == 3);
    REQUIRE(rgb.height() == 1);
    REQUIRE(rgb.channels() == 3);

    // Check RGB values (all channels same as grayscale)
    REQUIRE(rgb.data()[0] == 0);   REQUIRE(rgb.data()[1] == 0);
    REQUIRE(rgb.data()[2] == 0);
    REQUIRE(rgb.data()[3] == 128); REQUIRE(rgb.data()[4] == 128);
    REQUIRE(rgb.data()[5] == 128);
    REQUIRE(rgb.data()[6] == 255); REQUIRE(rgb.data()[7] == 255);
    REQUIRE(rgb.data()[8] == 255);
  }

  SECTION("reject empty image") {
    Image empty_img;
    auto result = ColorConverter::grayscaleToRgb(empty_img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("reject non-1-channel image") {
    auto img_result = Image::Create(10, 10, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = ColorConverter::grayscaleToRgb(img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("ColorConverter - rgbToHsv", "[io][color_converter]") {
  SECTION("convert RGB to HSV") {
    auto img_result = Image::Create(3, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Pure red
    img.data()[0] = 255; img.data()[1] = 0;   img.data()[2] = 0;
    // Pure green
    img.data()[3] = 0;   img.data()[4] = 255; img.data()[5] = 0;
    // Pure blue
    img.data()[6] = 0;   img.data()[7] = 0;   img.data()[8] = 255;

    auto result = ColorConverter::rgbToHsv(img);

    REQUIRE(result.has_value());
    const Image& hsv = result.value();
    REQUIRE(hsv.width() == 3);
    REQUIRE(hsv.height() == 1);
    REQUIRE(hsv.channels() == 3);

    // Red: H=0, S=255, V=255
    REQUIRE(hsv.data()[0] == 0);    // H
    REQUIRE(hsv.data()[1] == 255);  // S
    REQUIRE(hsv.data()[2] == 255);  // V

    // Green: H=60, S=255, V=255 (OpenCV uses H/2 for 8-bit)
    REQUIRE(hsv.data()[3] == 60);   // H
    REQUIRE(hsv.data()[4] == 255);  // S
    REQUIRE(hsv.data()[5] == 255);  // V

    // Blue: H=120, S=255, V=255
    REQUIRE(hsv.data()[6] == 120);  // H
    REQUIRE(hsv.data()[7] == 255);  // S
    REQUIRE(hsv.data()[8] == 255);  // V
  }

  SECTION("convert white RGB to HSV") {
    auto img_result = Image::Create(1, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    img.data()[0] = 255; img.data()[1] = 255; img.data()[2] = 255;

    auto result = ColorConverter::rgbToHsv(img);

    REQUIRE(result.has_value());
    const Image& hsv = result.value();

    // White: H=0, S=0, V=255
    REQUIRE(hsv.data()[0] == 0);    // H (undefined, but OpenCV uses 0)
    REQUIRE(hsv.data()[1] == 0);    // S
    REQUIRE(hsv.data()[2] == 255);  // V
  }

  SECTION("convert black RGB to HSV") {
    auto img_result = Image::Create(1, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    img.data()[0] = 0; img.data()[1] = 0; img.data()[2] = 0;

    auto result = ColorConverter::rgbToHsv(img);

    REQUIRE(result.has_value());
    const Image& hsv = result.value();

    // Black: H=0, S=0, V=0
    REQUIRE(hsv.data()[0] == 0);  // H
    REQUIRE(hsv.data()[1] == 0);  // S
    REQUIRE(hsv.data()[2] == 0);  // V
  }

  SECTION("reject empty image") {
    Image empty_img;
    auto result = ColorConverter::rgbToHsv(empty_img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("reject non-3-channel image") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = ColorConverter::rgbToHsv(img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("ColorConverter - hsvToRgb", "[io][color_converter]") {
  SECTION("convert HSV to RGB") {
    auto img_result = Image::Create(3, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Red: H=0, S=255, V=255
    img.data()[0] = 0;   img.data()[1] = 255; img.data()[2] = 255;
    // Green: H=60, S=255, V=255
    img.data()[3] = 60;  img.data()[4] = 255; img.data()[5] = 255;
    // Blue: H=120, S=255, V=255
    img.data()[6] = 120; img.data()[7] = 255; img.data()[8] = 255;

    auto result = ColorConverter::hsvToRgb(img);

    REQUIRE(result.has_value());
    const Image& rgb = result.value();
    REQUIRE(rgb.width() == 3);
    REQUIRE(rgb.height() == 1);
    REQUIRE(rgb.channels() == 3);

    // Red
    REQUIRE(rgb.data()[0] == 255); REQUIRE(rgb.data()[1] == 0);
    REQUIRE(rgb.data()[2] == 0);
    // Green
    REQUIRE(rgb.data()[3] == 0);   REQUIRE(rgb.data()[4] == 255);
    REQUIRE(rgb.data()[5] == 0);
    // Blue
    REQUIRE(rgb.data()[6] == 0);   REQUIRE(rgb.data()[7] == 0);
    REQUIRE(rgb.data()[8] == 255);
  }

  SECTION("reject empty image") {
    Image empty_img;
    auto result = ColorConverter::hsvToRgb(empty_img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }

  SECTION("reject non-3-channel image") {
    auto img_result = Image::Create(10, 10, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    auto result = ColorConverter::hsvToRgb(img);

    REQUIRE(!result.has_value());
    REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  }
}

TEST_CASE("ColorConverter - round-trip conversions", "[io][color_converter]") {
  SECTION("RGB -> BGR -> RGB preserves values") {
    auto img_result = Image::Create(4, 4, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>((i * 7) % 256);
    }

    auto bgr_result = ColorConverter::rgbToBgr(img);
    REQUIRE(bgr_result.has_value());

    auto rgb_result = ColorConverter::bgrToRgb(bgr_result.value());
    REQUIRE(rgb_result.has_value());

    const Image& recovered = rgb_result.value();
    for (uint32_t i = 0; i < img.size(); ++i) {
      REQUIRE(recovered.data()[i] == img.data()[i]);
    }
  }

  SECTION("RGB -> HSV -> RGB approximately preserves values") {
    auto img_result = Image::Create(4, 4, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>((i * 17) % 256);
    }

    auto hsv_result = ColorConverter::rgbToHsv(img);
    REQUIRE(hsv_result.has_value());

    auto rgb_result = ColorConverter::hsvToRgb(hsv_result.value());
    REQUIRE(rgb_result.has_value());

    // HSV conversion may have minor rounding errors
    const Image& recovered = rgb_result.value();
    for (uint32_t i = 0; i < img.size(); ++i) {
      int diff = std::abs(static_cast<int>(recovered.data()[i]) -
                         static_cast<int>(img.data()[i]));
      REQUIRE(diff <= 1);  // Allow ±1 due to rounding
    }
  }

  SECTION("Grayscale -> RGB -> Grayscale preserves values") {
    auto img_result = Image::Create(4, 4, 1);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    for (uint32_t i = 0; i < img.size(); ++i) {
      img.data()[i] = static_cast<uint8_t>((i * 11) % 256);
    }

    auto rgb_result = ColorConverter::grayscaleToRgb(img);
    REQUIRE(rgb_result.has_value());

    auto gray_result = ColorConverter::rgbToGrayscale(rgb_result.value());
    REQUIRE(gray_result.has_value());

    // Since grayscaleToRgb replicates to all channels,
    // rgbToGrayscale should recover the same value
    const Image& recovered = gray_result.value();
    for (uint32_t i = 0; i < img.size(); ++i) {
      REQUIRE(recovered.data()[i] == img.data()[i]);
    }
  }
}

TEST_CASE("ColorConverter - conversion accuracy", "[io][color_converter]") {
  SECTION("grayscale formula accuracy") {
    auto img_result = Image::Create(1, 1, 3);
    REQUIRE(img_result.has_value());
    Image img = std::move(img_result.value());

    // Test known values
    img.data()[0] = 100;  // R
    img.data()[1] = 150;  // G
    img.data()[2] = 200;  // B

    auto result = ColorConverter::rgbToGrayscale(img);
    REQUIRE(result.has_value());

    // Expected: 0.299*100 + 0.587*150 + 0.114*200 = 140.75 ≈ 141
    const uint8_t expected = 141;
    REQUIRE(result.value().data()[0] == expected);
  }
}
