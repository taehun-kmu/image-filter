Troubleshooting Guide
=====================

This guide helps you resolve common issues when using the image-filter library.

Build Errors
------------

**CMake Configuration Fails**

*Symptom*: CMake cannot find required dependencies like OpenCV.

*Solution*: Ensure OpenCV is installed and CMake can find it:

.. code-block:: bash

   cmake -DCMAKE_PREFIX_PATH=/path/to/opencv ..

**Compilation Errors with C++20**

*Symptom*: Compiler errors about missing C++20 features.

*Solution*: Use a compiler with C++20 support (GCC 10+, Clang 10+, MSVC 2019+).

Runtime Errors
--------------

**Image Loading Fails**

*Symptom*: ``Result::IsError()`` returns true when loading images.

*Solution*: Check file path is correct and format is supported (PNG, JPEG, BMP, RAW).

**Filter Application Returns Error**

*Symptom*: Filter returns error when processing image.

*Solution*: Verify image dimensions and format are compatible with the filter requirements.

Performance Issues
------------------

**Slow Filter Processing**

*Problem*: Filters run slower than expected.

*Solutions*:

- Build in Release mode with optimizations enabled
- Use filters with SIMD optimizations (BoxBlur, GaussianBlur)
- Process images in batches using Pipeline for better cache utilization

**High Memory Usage**

*Problem*: Application uses excessive memory.

*Solution*: Use the memory pool for batch processing to reuse buffers.

Platform-Specific Problems
---------------------------

**Linux: OpenCV Not Found**

*Solution*: Install OpenCV development package:

.. code-block:: bash

   sudo apt-get install libopencv-dev

**Windows: Missing DLL Errors**

*Solution*: Ensure OpenCV DLLs are in PATH or copy them to executable directory.

**macOS: Compiler Issues**

*Solution*: Install Xcode Command Line Tools and use Homebrew for dependencies.

Getting Help
------------

If you cannot resolve your issue:

- Check `GitHub Issues <https://github.com/your-org/image-filter/issues>`_
- Open a new issue with details about your problem
- Include compiler version, OS, and minimal reproduction code
