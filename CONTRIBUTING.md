# Contributing to image-filter

Thank you for your interest in contributing to image-filter! This document provides guidelines and information for contributors.

## Development Setup

### Prerequisites

- C++20 compatible compiler (GCC 9+, Clang 10+, MSVC 2019+)
- CMake 3.16 or higher
- OpenCV library (libopencv-dev on Ubuntu)
- Git

### Building from Source

```bash
# Clone the repository
git clone https://github.com/username/image-filter.git
cd image-filter

# Create build directory
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build the library
cmake --build build -j$(nproc)

# Run tests
cd build && ctest --output-on-failure
```

### Building with Coverage

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
cmake --build build -j$(nproc)
cd build && ctest

# Generate coverage report
lcov --capture --directory . --output-file coverage.info
lcov --remove coverage.info '/usr/*' '*/test/*' '*/_deps/*' --output-file coverage_filtered.info
lcov --list coverage_filtered.info
```

## Continuous Integration

The project uses GitHub Actions for continuous integration. The CI pipeline includes:

### Build and Test
- **Platforms**: Ubuntu 22.04, Ubuntu 20.04
- **Compilers**: GCC 11, GCC 9, Clang 14
- **Tests**: All 32 test suites must pass
- **Timeout**: 300 seconds per test

### Code Coverage
- **Tool**: lcov with GCC 11
- **Threshold**: 80% line coverage (required)
- **Function Coverage**: 100% (target)
- **Upload**: Results uploaded to Codecov

### Performance Benchmarks
- **Platform**: Ubuntu 22.04 with GCC 11
- **Tests**: Comprehensive benchmark suite
- **Targets**: All filters must meet performance requirements

### Quality Gates
- Line coverage >= 80% (enforced)
- All tests pass
- No build warnings with -Wall -Wextra -Wpedantic

### Documentation
- Doxygen documentation generates without errors
- API docs uploaded as artifact

## Code Style

### General Guidelines
- Follow C++20 best practices
- Use modern C++ features (auto, smart pointers, etc.)
- Avoid raw pointers except for FFI boundaries
- Prefer stack allocation over heap when possible

### Naming Conventions
- **Classes**: PascalCase (e.g., `ImageFilter`, `MemoryPool`)
- **Functions/Methods**: camelCase (e.g., `applyFilter`, `allocate`)
- **Variables**: snake_case (e.g., `image_data`, `buffer_size`)
- **Constants**: kPascalCase (e.g., `kMaxBufferSize`)
- **Namespaces**: lowercase (e.g., `imagefilter::core`)

### File Organization
- **Headers**: `library/include/imagefilter/`
- **Sources**: `library/src/` or `library/source/`
- **Tests**: `test/unit/`, `test/integration/`, `test/stress/`
- **Benchmarks**: `test/benchmark/`

### Header Guards
Use pragma once:
```cpp
#pragma once
// or
#ifndef IMAGEFILTER__COMPONENT__FILE_HPP_
#define IMAGEFILTER__COMPONENT__FILE_HPP_
// ...
#endif
```

### License Headers
All source files must include MIT license header:
```cpp
// SPDX-License-Identifier: MIT
// Copyright (c) 2024 image-filter contributors
```

## Testing Requirements

### Unit Tests
- All public APIs must have unit tests
- Test both success and error cases
- Use Catch2 test framework
- Target: 100% function coverage, 80%+ line coverage

### Integration Tests
- Test end-to-end workflows
- Use real images, not just synthetic data
- Verify output correctness, not just "no crashes"
- Test format conversions

### Performance Tests
- All filters must meet documented performance targets
- 1280x720 test images
- Use Catch2 BENCHMARK macro
- Report timing in milliseconds

### Memory Tests
- Verify 1GB memory limit enforcement
- Test large batches
- Check for memory leaks

### Thread Safety Tests
- Concurrent filter application
- Batch processing with multiple thread counts
- Memory pool isolation

## Pull Request Process

1. **Fork and Branch**
   - Fork the repository
   - Create a feature branch: `git checkout -b feature/my-feature`

2. **Make Changes**
   - Write code following style guidelines
   - Add tests for new functionality
   - Update documentation as needed

3. **Test Locally**
   - Run all tests: `ctest`
   - Check coverage: `ENABLE_COVERAGE=ON`
   - Run benchmarks
   - Build documentation: `make docs`

4. **Commit**
   - Write clear commit messages
   - Reference issues if applicable
   - Sign commits if possible

5. **Push and Create PR**
   - Push to your fork
   - Create pull request against `main` branch
   - Fill out PR template
   - Wait for CI to pass

6. **Code Review**
   - Address review comments
   - Update PR as needed
   - Maintain clean commit history

7. **Merge**
   - Squash and merge when approved
   - Delete feature branch after merge

## Adding New Features

### New Filter
1. Create header in `library/include/imagefilter/filters/`
2. Implement in `library/src/filters/`
3. Add unit tests in `test/unit/filters/`
4. Add benchmark in `test/benchmark/`
5. Update CMakeLists.txt
6. Document in header file
7. Add example usage

### New Format Adapter
1. Inherit from `FormatAdapter`
2. Implement `read()` and `write()`
3. Add tests with real files
4. Document color space handling
5. Update format support docs

## Documentation

### Code Documentation
- Use Doxygen format for all public APIs
- Include brief description, parameters, return values, exceptions
- Add usage examples for complex APIs
- Document thread safety guarantees

### User Documentation
- Update README.md for new features
- Add examples to `examples/` directory
- Update architecture guide if needed
- Keep CHANGELOG.md up to date

## Release Process

1. Update version in CMakeLists.txt
2. Update CHANGELOG.md
3. Tag release: `git tag -a v0.2.0 -m "Release v0.2.0"`
4. Push tag: `git push origin v0.2.0`
5. Create GitHub release
6. Build and upload artifacts

## Getting Help

- **Issues**: https://github.com/username/image-filter/issues
- **Discussions**: https://github.com/username/image-filter/discussions
- **Email**: maintainer@example.com

## License

By contributing, you agree that your contributions will be licensed under the MIT License.
