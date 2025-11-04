#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2024 image-filter contributors
#
# Release package creation script for image-filter v0.1.0
#
# This script:
# - Builds the library in release mode
# - Runs all tests and benchmarks
# - Generates documentation
# - Creates source tarball
# - Validates the release package

set -e  # Exit on error

# Configuration
VERSION="0.1.0"
PROJECT_NAME="image-filter"
RELEASE_DIR="release"
BUILD_DIR="build_release"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Helper functions
log_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check prerequisites
check_prerequisites() {
    log_info "Checking prerequisites..."

    if ! command -v cmake &> /dev/null; then
        log_error "CMake is not installed"
        exit 1
    fi

    if ! command -v g++ &> /dev/null; then
        log_error "G++ compiler is not installed"
        exit 1
    fi

    if ! command -v doxygen &> /dev/null; then
        log_warning "Doxygen is not installed - documentation will not be generated"
    fi

    log_info "Prerequisites check passed"
}

# Clean previous build
clean_build() {
    log_info "Cleaning previous build..."

    if [ -d "$BUILD_DIR" ]; then
        rm -rf "$BUILD_DIR"
    fi

    if [ -d "$RELEASE_DIR" ]; then
        rm -rf "$RELEASE_DIR"
    fi

    mkdir -p "$BUILD_DIR"
    mkdir -p "$RELEASE_DIR"

    log_info "Clean complete"
}

# Build library in release mode
build_library() {
    log_info "Building library in release mode..."

    cmake -B "$BUILD_DIR" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$PWD/$RELEASE_DIR/install"

    cmake --build "$BUILD_DIR" -j$(nproc)

    log_info "Build complete"
}

# Run all tests
run_tests() {
    log_info "Running all tests..."

    cd "$BUILD_DIR"
    ctest --output-on-failure --timeout 300

    if [ $? -eq 0 ]; then
        log_info "All tests passed"
    else
        log_error "Tests failed"
        exit 1
    fi

    cd ..
}

# Run benchmarks
run_benchmarks() {
    log_info "Running performance benchmarks..."

    if [ -f "$BUILD_DIR/benchmark_comprehensive" ]; then
        "$BUILD_DIR/benchmark_comprehensive" > "$RELEASE_DIR/benchmark_results.txt" 2>&1 || true
        log_info "Benchmark results saved to $RELEASE_DIR/benchmark_results.txt"
    else
        log_warning "Benchmark executable not found"
    fi
}

# Generate documentation
generate_docs() {
    log_info "Generating documentation..."

    if command -v doxygen &> /dev/null; then
        doxygen Doxyfile > /dev/null 2>&1

        if [ -d "docs/html" ]; then
            cp -r docs/html "$RELEASE_DIR/api-docs"
            log_info "API documentation generated"
        else
            log_warning "Documentation generation failed"
        fi
    else
        log_warning "Doxygen not available, skipping documentation"
    fi
}

# Create source tarball
create_tarball() {
    log_info "Creating source tarball..."

    TARBALL_NAME="$PROJECT_NAME-$VERSION-src.tar.gz"

    # Create list of files to include
    tar -czf "$RELEASE_DIR/$TARBALL_NAME" \
        --exclude='.git' \
        --exclude='build*' \
        --exclude='release' \
        --exclude='*.o' \
        --exclude='*.a' \
        --exclude='*.gcda' \
        --exclude='*.gcno' \
        --exclude='test_*' \
        --exclude='benchmark_*' \
        --exclude='*.log' \
        CMakeLists.txt \
        LICENSE \
        README.md \
        CHANGELOG.md \
        CONTRIBUTING.md \
        Doxyfile \
        library/ \
        test/ \
        examples/ \
        docs/ \
        cmake/ \
        scripts/ \
        .github/ \
        2>/dev/null || log_warning "Some files may not exist"

    log_info "Source tarball created: $RELEASE_DIR/$TARBALL_NAME"
}

# Install library
install_library() {
    log_info "Installing library to staging directory..."

    cmake --install "$BUILD_DIR" --prefix "$RELEASE_DIR/install"

    log_info "Installation complete"
}

# Create release notes
create_release_notes() {
    log_info "Creating release notes..."

    cat > "$RELEASE_DIR/RELEASE_NOTES.txt" << 'EOF'
image-filter v0.1.0 Release Notes
==================================

Release Date: 2025-11-04

This is the initial release of image-filter, a high-performance C++20 image
processing library.

Key Features:
-------------
- 14 image filters (blur, sharpen, edge detection, morphological operations)
- Multi-format support (PNG, JPEG, BMP, RAW)
- High-performance SIMD-optimized operations
- Thread-safe concurrent processing
- Memory-efficient batch processing
- Comprehensive test suite (240+ tests, 94.9% coverage)

Requirements:
-------------
- C++20 compatible compiler (GCC 9+, Clang 10+, MSVC 2019+)
- CMake 3.16 or higher
- OpenCV library

Installation:
-------------
1. Extract the source tarball
2. Run: cmake -B build -DCMAKE_BUILD_TYPE=Release
3. Run: cmake --build build
4. Run: sudo cmake --install build

Documentation:
--------------
- API documentation included in api-docs/
- User guide in docs/
- Examples in examples/

For more information, see README.md and CHANGELOG.md

License: MIT
EOF

    log_info "Release notes created"
}

# Validate package
validate_package() {
    log_info "Validating release package..."

    # Check tarball exists
    if [ ! -f "$RELEASE_DIR/$PROJECT_NAME-$VERSION-src.tar.gz" ]; then
        log_error "Source tarball not found"
        exit 1
    fi

    # Check tarball can be extracted
    TEMP_DIR=$(mktemp -d)
    tar -xzf "$RELEASE_DIR/$PROJECT_NAME-$VERSION-src.tar.gz" -C "$TEMP_DIR" || {
        log_error "Failed to extract tarball"
        rm -rf "$TEMP_DIR"
        exit 1
    }
    rm -rf "$TEMP_DIR"

    # Check installation directory
    if [ ! -d "$RELEASE_DIR/install" ]; then
        log_error "Installation directory not found"
        exit 1
    fi

    # Check headers are installed
    if [ ! -d "$RELEASE_DIR/install/include/imagefilter" ]; then
        log_error "Headers not installed"
        exit 1
    fi

    # Check library is installed
    if [ ! -f "$RELEASE_DIR/install/lib/libimagefilter.a" ] && [ ! -f "$RELEASE_DIR/install/lib64/libimagefilter.a" ]; then
        log_error "Library not installed"
        exit 1
    fi

    log_info "Package validation passed"
}

# Create SHA256 checksums
create_checksums() {
    log_info "Creating checksums..."

    cd "$RELEASE_DIR"
    sha256sum "$PROJECT_NAME-$VERSION-src.tar.gz" > "$PROJECT_NAME-$VERSION-src.tar.gz.sha256"
    cd ..

    log_info "Checksums created"
}

# Print summary
print_summary() {
    log_info "================================================"
    log_info "Release package creation complete!"
    log_info "================================================"
    log_info "Version: $VERSION"
    log_info "Release directory: $RELEASE_DIR/"
    log_info ""
    log_info "Artifacts:"
    log_info "  - Source tarball: $PROJECT_NAME-$VERSION-src.tar.gz"
    log_info "  - Installation: install/"
    log_info "  - Documentation: api-docs/"
    log_info "  - Checksums: $PROJECT_NAME-$VERSION-src.tar.gz.sha256"
    log_info "  - Release notes: RELEASE_NOTES.txt"
    log_info ""
    log_info "Next steps:"
    log_info "  1. Review release notes and artifacts"
    log_info "  2. Test installation from tarball"
    log_info "  3. Create git tag: git tag -a v$VERSION -m 'Release v$VERSION'"
    log_info "  4. Push tag: git push origin v$VERSION"
    log_info "  5. Create GitHub release with artifacts"
    log_info "================================================"
}

# Main execution
main() {
    log_info "Starting release package creation for $PROJECT_NAME v$VERSION"

    check_prerequisites
    clean_build
    build_library
    run_tests
    run_benchmarks
    generate_docs
    install_library
    create_tarball
    create_checksums
    create_release_notes
    validate_package
    print_summary
}

# Run main
main
