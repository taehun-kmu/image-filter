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
#include <catch2/benchmark/catch_benchmark.hpp>

#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"
#include "imagefilter/filters/edge_detection.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/sepia.hpp"
#include "imagefilter/filters/brightness_contrast.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/filters/median.hpp"
#include "imagefilter/filters/sobel.hpp"
#include "imagefilter/filters/canny.hpp"
#include "imagefilter/filters/erosion.hpp"
#include "imagefilter/filters/dilation.hpp"
#include "imagefilter/filters/opening.hpp"
#include "imagefilter/filters/closing.hpp"
#include "imagefilter/core/image.hpp"
#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;
using namespace imagefilter::filters;

// Helper function to create test image
Image create_test_image(uint32_t width, uint32_t height, uint32_t channels) {
  auto img_result = Image::Create(width, height, channels);
  if (!img_result.has_value()) {
    throw std::runtime_error("Failed to create test image");
  }
  Image img = std::move(img_result.value());

  // Fill with test pattern
  uint8_t* data = img.data();
  for (size_t i = 0; i < img.size(); ++i) {
    data[i] = static_cast<uint8_t>((i * 73) % 256);
  }

  return img;
}

// 640x480 VGA Resolution Benchmarks
TEST_CASE("Basic filters - 640x480", "[benchmark][basic][vga]") {
  Image img = create_test_image(640, 480, 3);

  BENCHMARK("BoxBlur 3x3") {
    BoxBlur filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("BoxBlur 5x5") {
    BoxBlur filter(5);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sharpen 3x3") {
    Sharpen filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("EdgeDetection") {
    EdgeDetection filter;
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Color filters - 640x480", "[benchmark][color][vga]") {
  Image img = create_test_image(640, 480, 3);

  BENCHMARK("Grayscale") {
    Grayscale filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sepia") {
    Sepia filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("BrightnessContrast (1.2, 1.1)") {
    BrightnessContrast filter(1.2, 1.1);
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Advanced filters - 640x480", "[benchmark][advanced][vga]") {
  Image img = create_test_image(640, 480, 3);

  BENCHMARK("Gaussian 5x5 sigma=1.0") {
    GaussianBlur filter(5, 1.0);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Median 3x3") {
    Median filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sobel") {
    Sobel filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("Canny (50, 150)") {
    Canny filter(50, 150);
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Morphological filters - 640x480", "[benchmark][morphology][vga]") {
  Image img = create_test_image(640, 480, 1);

  BENCHMARK("Erosion 3x3") {
    Erosion filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Dilation 3x3") {
    Dilation filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Opening 3x3") {
    Opening filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Closing 3x3") {
    Closing filter(3);
    return filter.apply(img).has_value();
  };
}

// 1280x720 HD Resolution Benchmarks
TEST_CASE("Basic filters - 1280x720", "[benchmark][basic][hd]") {
  Image img = create_test_image(1280, 720, 3);

  BENCHMARK("BoxBlur 3x3") {
    BoxBlur filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("BoxBlur 5x5") {
    BoxBlur filter(5);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sharpen 3x3") {
    Sharpen filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("EdgeDetection") {
    EdgeDetection filter;
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Color filters - 1280x720", "[benchmark][color][hd]") {
  Image img = create_test_image(1280, 720, 3);

  BENCHMARK("Grayscale") {
    Grayscale filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sepia") {
    Sepia filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("BrightnessContrast (1.2, 1.1)") {
    BrightnessContrast filter(1.2, 1.1);
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Advanced filters - 1280x720", "[benchmark][advanced][hd]") {
  Image img = create_test_image(1280, 720, 3);

  BENCHMARK("Gaussian 5x5 sigma=1.0") {
    GaussianBlur filter(5, 1.0);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Median 3x3") {
    Median filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sobel") {
    Sobel filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("Canny (50, 150)") {
    Canny filter(50, 150);
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Morphological filters - 1280x720", "[benchmark][morphology][hd]") {
  Image img = create_test_image(1280, 720, 1);

  BENCHMARK("Erosion 3x3") {
    Erosion filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Dilation 3x3") {
    Dilation filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Opening 3x3") {
    Opening filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Closing 3x3") {
    Closing filter(3);
    return filter.apply(img).has_value();
  };
}

// 1920x1080 Full HD Resolution Benchmarks
TEST_CASE("Basic filters - 1920x1080", "[benchmark][basic][fullhd]") {
  Image img = create_test_image(1920, 1080, 3);

  BENCHMARK("BoxBlur 3x3") {
    BoxBlur filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("BoxBlur 5x5") {
    BoxBlur filter(5);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sharpen 3x3") {
    Sharpen filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("EdgeDetection") {
    EdgeDetection filter;
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Color filters - 1920x1080", "[benchmark][color][fullhd]") {
  Image img = create_test_image(1920, 1080, 3);

  BENCHMARK("Grayscale") {
    Grayscale filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sepia") {
    Sepia filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("BrightnessContrast (1.2, 1.1)") {
    BrightnessContrast filter(1.2, 1.1);
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Advanced filters - 1920x1080", "[benchmark][advanced][fullhd]") {
  Image img = create_test_image(1920, 1080, 3);

  BENCHMARK("Gaussian 5x5 sigma=1.0") {
    GaussianBlur filter(5, 1.0);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Median 3x3") {
    Median filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Sobel") {
    Sobel filter;
    return filter.apply(img).has_value();
  };

  BENCHMARK("Canny (50, 150)") {
    Canny filter(50, 150);
    return filter.apply(img).has_value();
  };
}

TEST_CASE("Morphological filters - 1920x1080", "[benchmark][morphology][fullhd]") {
  Image img = create_test_image(1920, 1080, 1);

  BENCHMARK("Erosion 3x3") {
    Erosion filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Dilation 3x3") {
    Dilation filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Opening 3x3") {
    Opening filter(3);
    return filter.apply(img).has_value();
  };

  BENCHMARK("Closing 3x3") {
    Closing filter(3);
    return filter.apply(img).has_value();
  };
}

// Pipeline benchmarks
TEST_CASE("Pipeline - 1280x720", "[benchmark][pipeline][hd]") {
  Image img = create_test_image(1280, 720, 3);

  BENCHMARK("Pipeline: Grayscale + Gaussian + Sobel") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.0));
    pipeline.addFilter(std::make_unique<Sobel>());
    return pipeline.apply(img).has_value();
  };

  BENCHMARK("Pipeline: Sepia + BrightnessContrast") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Sepia>());
    pipeline.addFilter(std::make_unique<BrightnessContrast>(1.2, 1.1));
    return pipeline.apply(img).has_value();
  };

  BENCHMARK("Pipeline: BoxBlur + Sharpen") {
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<BoxBlur>(3));
    pipeline.addFilter(std::make_unique<Sharpen>());
    return pipeline.apply(img).has_value();
  };
}
