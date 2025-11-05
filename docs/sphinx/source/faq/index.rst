Frequently Asked Questions
===========================

General Questions
-----------------

**What is image-filter?**

image-filter is a high-performance C++ library for image processing operations including filters, transformations, and batch processing with SIMD optimizations.

**What image formats are supported?**

PNG, JPEG, BMP, and RAW formats are supported through format adapters built on OpenCV.

**What license is image-filter released under?**

image-filter is released under the MIT License, allowing free commercial and non-commercial use.

Usage Questions
---------------

**How do I load an image?**

Use the Image class with a format adapter:

.. code-block:: cpp

   auto result = Image::LoadFromFile("input.png");
   if (result.IsError()) {
       // Handle error
   }

**How do I apply a filter?**

Create a filter instance and use the Apply method:

.. code-block:: cpp

   BoxBlur blur(5);
   auto filtered = blur.Apply(image);

**Can I chain multiple filters?**

Yes, use the Pipeline class to chain filters efficiently:

.. code-block:: cpp

   Pipeline pipeline;
   pipeline.AddFilter(std::make_unique<BoxBlur>(5));
   pipeline.AddFilter(std::make_unique<Sharpen>());
   auto result = pipeline.Process(image);

Performance Questions
---------------------

**How fast is image-filter compared to other libraries?**

Refer to the performance guide for detailed benchmarks. SIMD-optimized filters provide 2-4x speedup over naive implementations.

**Which filters are SIMD-optimized?**

BoxBlur, GaussianBlur, and several color conversion operations have SIMD implementations.

**Should I use single-image or batch processing?**

Use batch processing via Pipeline when processing multiple images with the same filter chain for better cache performance.

**Does image-filter support multi-threading?**

Yes, filters with OpenMP support parallelize operations across CPU cores automatically.

Compatibility Questions
-----------------------

**What C++ standard is required?**

C++20 is required for concepts, ranges, and other modern features.

**Which compilers are supported?**

GCC 10+, Clang 10+, and MSVC 2019+ are officially supported.

**Does image-filter work on embedded systems?**

Yes, but you may need to disable SIMD or OpenMP for resource-constrained platforms.

**Is Windows supported?**

Yes, image-filter builds on Windows with MSVC and MinGW.

Contributing Questions
----------------------

**How can I contribute?**

See the Contributing guide for coding standards, testing requirements, and submission process.

**How do I add a new filter?**

Implement the IFilter interface and follow the filter implementation pattern documented in the API reference.

**Are there any coding standards?**

Yes, follow the coding standards documented in documents/standards/cpp/coding_style.md.

**How do I run tests?**

Build the project with tests enabled and run ``ctest`` or individual test executables.

**Where can I get help with contributing?**

Open a discussion on GitHub or ask questions in issues related to your contribution area.
