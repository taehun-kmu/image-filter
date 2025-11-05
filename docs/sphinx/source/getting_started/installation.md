# Installation Guide

This document provides detailed instructions for building and installing the ImageFilter library.

## Prerequisites

### Required Dependencies

- **CMake 3.16 or higher**: Build system generator
- **C++20 compatible compiler**:
  - GCC 10+
  - Clang 12+
  - MSVC 2019+
- **OpenCV 4.0+**: Computer vision library
  - Required components: core, imgcodecs, imgproc

### Optional Dependencies

- **OpenMP**: For parallel processing support (recommended)
- **Doxygen**: For generating API documentation
- **Dot (Graphviz)**: For enhanced documentation diagrams

### Installing Dependencies

#### Ubuntu/Debian

```bash
sudo apt-get update
sudo apt-get install -y cmake g++ libopencv-dev libomp-dev doxygen graphviz
```

#### macOS

```bash
brew install cmake opencv libomp doxygen graphviz
```

#### Windows

Use vcpkg for dependency management:

```powershell
vcpkg install opencv4
```

## Getting the Source Code

Clone the repository:

```bash
git clone https://github.com/yourusername/image-filter.git
cd image-filter
```

## Building the Library

### Standard Build

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the library
cmake --build . -j$(nproc)
```

### Build Options

Configure with custom options:

```bash
# Enable code coverage
cmake -DENABLE_COVERAGE=ON ..

# Specify installation prefix
cmake -DCMAKE_INSTALL_PREFIX=/usr/local ..

# Use a specific build type
cmake -DCMAKE_BUILD_TYPE=Release ..
```

Available build types:
- `Release`: Optimized build (default)
- `Debug`: Debug symbols, no optimization
- `RelWithDebInfo`: Optimized with debug symbols
- `MinSizeRel`: Size-optimized build

## Running Tests

Run the test suite to verify the build:

```bash
# Run all tests
ctest

# Run tests with verbose output
ctest --verbose

# Run specific test
./test_image
```

## Installing the Library

### System-Wide Installation

Install to the default system location (/usr/local):

```bash
sudo cmake --install build
```

### Local Installation

Install to a custom location (no root required):

```bash
cmake --install build --prefix $HOME/.local
```

### Specifying Install Prefix

Set the install prefix during configuration:

```bash
cmake -DCMAKE_INSTALL_PREFIX=/opt/imagefilter ..
cmake --build .
sudo cmake --install .
```

### Installation Layout

After installation, files are organized as follows:

```
<prefix>/
├── include/
│   └── imagefilter/
│       ├── core/
│       ├── filters/
│       ├── io/
│       └── utils/
├── lib/
│   ├── libimagefilter.a
│   └── cmake/
│       └── imagefilter/
│           ├── imagefilter-config.cmake
│           ├── imagefilter-config-version.cmake
│           └── imagefilter-targets.cmake
└── share/
    └── doc/
        └── image-filter/
            └── LICENSE
```

## Using in Your Project

### CMake Integration

After installation, use `find_package()` in your CMakeLists.txt:

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the installed ImageFilter library
find_package(imagefilter REQUIRED)

# Create your executable
add_executable(myapp main.cpp)

# Link against ImageFilter
target_link_libraries(myapp PRIVATE imagefilter::imagefilter)
```

### Setting CMAKE_PREFIX_PATH

If installed to a non-standard location, set CMAKE_PREFIX_PATH:

```bash
cmake -DCMAKE_PREFIX_PATH=/path/to/install ..
```

Or set it as an environment variable:

```bash
export CMAKE_PREFIX_PATH=/path/to/install
cmake ..
```

### Manual Compilation

If not using CMake, compile manually:

```bash
g++ -std=c++20 -I/path/to/install/include \
    myapp.cpp \
    -L/path/to/install/lib -limagefilter \
    $(pkg-config --cflags --libs opencv4) \
    -o myapp
```

## Troubleshooting

### CMake Cannot Find OpenCV

**Problem**: `CMake Error: Could not find OpenCV`

**Solution**: Set OpenCV_DIR to the OpenCV installation:

```bash
cmake -DOpenCV_DIR=/path/to/opencv/share/OpenCV ..
```

### Linker Cannot Find libimagefilter.a

**Problem**: `ld: cannot find -limagefilter`

**Solution**: Ensure the library path is in your LD_LIBRARY_PATH:

```bash
export LD_LIBRARY_PATH=/path/to/install/lib:$LD_LIBRARY_PATH
```

Or set RPATH during build:

```bash
cmake -DCMAKE_INSTALL_RPATH=/path/to/install/lib ..
```

### C++20 Compiler Not Found

**Problem**: CMake reports C++20 not supported

**Solution**: Specify a C++20 compatible compiler:

```bash
cmake -DCMAKE_CXX_COMPILER=g++-10 ..
```

### OpenMP Not Found

**Problem**: OpenMP support disabled

**Solution**: This is optional. To enable, install OpenMP development files:

```bash
# Ubuntu/Debian
sudo apt-get install libomp-dev

# macOS
brew install libomp
```

### SSE2 Not Supported

**Problem**: SSE2 not available

**Solution**: The library will automatically fall back to scalar implementations. This is normal on non-x86 architectures.

## Environment Variables

### CMAKE_PREFIX_PATH

Specify additional search paths for packages:

```bash
export CMAKE_PREFIX_PATH=/opt/opencv:/opt/imagefilter
```

### LD_LIBRARY_PATH (Linux)

Add library search paths:

```bash
export LD_LIBRARY_PATH=/path/to/install/lib:$LD_LIBRARY_PATH
```

### DYLD_LIBRARY_PATH (macOS)

Add library search paths on macOS:

```bash
export DYLD_LIBRARY_PATH=/path/to/install/lib:$DYLD_LIBRARY_PATH
```

## Uninstallation

To uninstall the library:

```bash
# If using system-wide installation
sudo rm -rf /usr/local/include/imagefilter
sudo rm -f /usr/local/lib/libimagefilter.a
sudo rm -rf /usr/local/lib/cmake/imagefilter
sudo rm -rf /usr/local/share/doc/image-filter
```

CMake does not provide a built-in uninstall target, but you can use the install manifest:

```bash
# From build directory
sudo xargs rm < install_manifest.txt
```

## Generating Documentation

To build API documentation with Doxygen:

```bash
# From build directory
make docs

# Documentation will be generated in docs/html/
# Open docs/html/index.html in a browser
```

## Next Steps

- Read the [API Documentation](../docs/html/index.html)
- Explore [Examples](../examples/)
- Review [Performance Guide](performance.md)
- Check out [Usage Examples](usage.md)
