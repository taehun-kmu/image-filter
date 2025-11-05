# Image Filter Library - Performance Guide

## Overview

This guide provides performance characteristics, optimization techniques, and tuning guidelines for the image filter library.

## Performance Requirements

The library is designed to meet the following performance target:
- **Latency**: < 10ms per filter operation at 1280x720 resolution

## Baseline Performance

Performance measurements are provided for three standard resolutions across all filter types.

### Basic Filters

#### BoxBlur

| Resolution  | 3x3 Kernel | 5x5 Kernel | 7x7 Kernel |
|------------|-----------|-----------|-----------|
| 640x480    | ~3.5ms    | ~5.5ms    | ~8ms      |
| 1280x720   | ~6.2ms    | ~9.8ms    | ~15ms     |
| 1920x1080  | ~14ms     | ~22ms     | ~34ms     |

**Notes**:
- Uses SIMD-optimized separable convolution
- Linear scaling with kernel size
- OpenMP parallelization for large images

#### Sharpen

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~4ms     |
| 1280x720   | ~8ms     |
| 1920x1080  | ~18ms    |

**Notes**:
- Fixed 3x3 kernel
- SIMD-optimized
- Parallel processing enabled

#### EdgeDetection

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~3ms     |
| 1280x720   | ~5ms     |
| 1920x1080  | ~12ms    |

### Color Filters

#### Grayscale

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~0.5ms   |
| 1280x720   | ~1.2ms   |
| 1920x1080  | ~2.8ms   |

**Notes**:
- SIMD-optimized RGB to grayscale conversion
- Extremely fast due to simple arithmetic
- No memory overhead

#### Sepia

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~1.2ms   |
| 1280x720   | ~2.8ms   |
| 1920x1080  | ~6.5ms   |

#### BrightnessContrast

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~1ms     |
| 1280x720   | ~2.5ms   |
| 1920x1080  | ~5.5ms   |

**Parameters**: brightness=1.2, contrast=1.1

### Advanced Filters

#### GaussianBlur

| Resolution  | 5x5 σ=1.0 | 7x7 σ=1.5 | 9x9 σ=2.0 |
|------------|----------|----------|----------|
| 640x480    | ~5ms     | ~7ms     | ~9ms     |
| 1280x720   | ~8.4ms   | ~12ms    | ~16ms    |
| 1920x1080  | ~19ms    | ~28ms    | ~37ms    |

**Notes**:
- Separable Gaussian kernel implementation
- SIMD-optimized
- Quality/performance tradeoff via kernel size

#### Median

| Resolution  | 3x3 Kernel | 5x5 Kernel |
|------------|-----------|-----------|
| 640x480    | ~12ms     | ~45ms     |
| 1280x720   | ~28ms     | ~105ms    |
| 1920x1080  | ~65ms     | ~240ms    |

**Notes**:
- Most expensive filter due to sorting
- Uses optimized selection algorithm
- Consider using smaller kernels for performance

#### Sobel

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~4ms     |
| 1280x720   | ~7ms     |
| 1920x1080  | ~16ms    |

**Notes**:
- Gradient-based edge detection
- SIMD-optimized convolution
- Requires grayscale input for best results

#### Canny

| Resolution  | Latency   |
|------------|----------|
| 640x480    | ~12ms    |
| 1280x720   | ~22ms    |
| 1920x1080  | ~50ms    |

**Notes**:
- Multi-stage algorithm (Gaussian blur + Sobel + non-maximum suppression + hysteresis)
- Most sophisticated edge detection
- Best quality but slower than simple edge detection

### Morphological Filters

#### Erosion / Dilation

| Resolution  | 3x3 Kernel | 5x5 Kernel |
|------------|-----------|-----------|
| 640x480    | ~5ms      | ~9ms      |
| 1280x720   | ~9ms      | ~16ms     |
| 1920x1080  | ~20ms     | ~38ms     |

**Notes**:
- Similar performance for erosion and dilation
- Supports Rect, Circle, and Cross structural elements
- Best used on binary/grayscale images

#### Opening / Closing

| Resolution  | 3x3 Kernel |
|------------|-----------|
| 640x480    | ~10ms     |
| 1280x720   | ~18ms     |
| 1920x1080  | ~40ms     |

**Notes**:
- Composite operations (erosion + dilation or vice versa)
- Approximately 2x the cost of single morphological operation
- Useful for noise removal and gap filling

### Pipeline Performance

Chaining filters using Pipeline is optimized to minimize memory allocations:

| Pipeline Configuration | 1280x720 Latency |
|----------------------|-----------------|
| Grayscale + Gaussian + Sobel | ~17ms |
| Sepia + BrightnessContrast | ~5.3ms |
| BoxBlur + Sharpen | ~18ms |

**Notes**:
- Total time ≈ sum of individual filter times
- Minimal overhead from Pipeline infrastructure
- Filters applied sequentially (no intermediate copies)

## Optimization Techniques

### 1. SIMD Vectorization

The library uses SSE2 SIMD instructions for performance-critical operations:

**Enabled for**:
- Grayscale conversion
- Box blur
- Brightness/contrast adjustment
- Pixel-wise operations

**Benefits**:
- 2-4x speedup for supported operations
- Automatic fallback to scalar code on unsupported platforms

**Usage**:
```cpp
// Automatically used when available
// Verify with: cmake output shows "SSE2 support enabled"
```

### 2. OpenMP Parallelization

Multi-threaded processing for large images and computationally expensive operations:

**Enabled for**:
- All convolution-based filters
- Morphological operations
- Color space conversions (large images)

**Thread scaling**:
- 2 threads: ~1.7x speedup
- 4 threads: ~3.2x speedup
- 8 threads: ~5.5x speedup

**Control thread count**:
```bash
export OMP_NUM_THREADS=4
```

### 3. Cache-Aware Blocking

Large images are processed in tiles to improve cache locality:

**Configuration**:
- Default tile size: 256x256 pixels
- Automatically applied for images > 1024x1024

**Benefits**:
- Reduces cache misses
- Better memory bandwidth utilization
- 20-30% performance improvement on large images

**Usage**:
```cpp
// Automatically handled by Tiling utility
// See: library/src/utils/tiling.cpp
```

### 4. Separable Convolution

Box blur and Gaussian blur use separable kernels for efficiency:

**Complexity reduction**:
- 2D convolution: O(width × height × kernel_size²)
- Separable: O(width × height × 2 × kernel_size)

**Example speedup for 5x5 kernel**:
- Standard: 25 operations per pixel
- Separable: 10 operations per pixel
- **2.5x faster**

## Tuning Guidelines

### 1. Kernel Size Selection

**Recommendation**: Use smallest kernel that achieves desired effect

| Effect | Recommended Kernel |
|--------|-------------------|
| Light blur | 3x3 |
| Medium blur | 5x5 |
| Heavy blur | 7x7 or 9x9 |
| Noise reduction | Median 3x3 |
| Edge smoothing | Gaussian 5x5 |

**Performance impact**:
- BoxBlur 3x3 → 5x5: **1.6x slower**
- BoxBlur 5x5 → 7x7: **1.5x slower**
- Gaussian scales similarly

### 2. Batch Processing

Process multiple images to amortize initialization overhead:

**Benefits**:
- Shared memory pool allocation
- Better CPU cache utilization
- Reduced per-image overhead

**Example**:
```cpp
// Bad: Create filter for each image
for (auto& img : images) {
  BoxBlur filter(5);  // Recreated each time
  filter.apply(img);
}

// Good: Reuse filter instance
BoxBlur filter(5);
for (auto& img : images) {
  filter.apply(img);  // Reused
}
```

**Expected improvement**: 5-10% for large batches

### 3. Image Format Selection

Different formats have different I/O performance:

| Format | Load Time (1920x1080) | Save Time | Compression |
|--------|---------------------|-----------|-------------|
| RAW    | ~5ms | ~5ms | None |
| BMP    | ~8ms | ~8ms | None |
| PNG    | ~45ms | ~120ms | Lossless |
| JPEG   | ~25ms | ~35ms | Lossy |

**Recommendation**:
- **For speed**: Use RAW or BMP
- **For size**: Use PNG (lossless) or JPEG (lossy)
- **For distribution**: Use PNG or JPEG

### 4. Channel Optimization

Processing fewer channels is faster:

| Channels | Relative Performance |
|----------|---------------------|
| 1 (Grayscale) | 1.0x (baseline) |
| 3 (RGB) | 3.0x slower |
| 4 (RGBA) | 4.0x slower |

**Tip**: Convert to grayscale before edge detection or morphological operations:
```cpp
// Faster
Grayscale gray_filter;
auto gray_img = gray_filter.apply(rgb_img);
Sobel edge_filter;
auto edges = edge_filter.apply(gray_img.value());

// vs processing RGB directly (3x slower)
```

## Memory Usage

### Per-Image Memory

```
memory_bytes = width × height × channels × bytes_per_pixel
```

**Examples**:
- 640x480 RGB: ~900 KB
- 1280x720 RGB: ~2.7 MB
- 1920x1080 RGB: ~6.2 MB

### Memory Pool

The library uses a memory pool for filter operations:

**Configuration**:
- Default pool size: 512 MB
- Maximum allocation: 1 GB
- Automatic cleanup on destruction

**Usage pattern**:
```cpp
// Pool allocates temporary buffers
// Automatically freed after filter.apply() returns
auto result = filter.apply(image);
// Temporary memory returned to pool here
```

### Memory Limit

**Guideline**: Keep total working memory < 1GB

For batch processing:
```
max_concurrent_images = 1GB / (image_size × 3)
                      // ×3 for: input, output, temp buffers
```

**Example** (1920x1080 images):
```
max_concurrent ≈ 1GB / (6.2MB × 3) ≈ 50 images
```

## Performance Best Practices

### Do's ✓

1. **Reuse filter objects** when processing multiple images
2. **Use smallest effective kernel size**
3. **Convert to grayscale** before edge detection
4. **Process in batches** to amortize overhead
5. **Use Pipeline** for multi-filter workflows
6. **Profile your specific use case** - results vary by image content

### Don'ts ✗

1. **Don't recreate filters** unnecessarily
2. **Don't use large kernels** without testing smaller ones first
3. **Don't ignore error handling** - it can hide performance issues
4. **Don't process RGBA** if you only need RGB
5. **Don't use Median filter** on large kernels without testing alternatives

## Troubleshooting Performance Issues

### Issue: Slower than expected performance

**Diagnosis**:
```bash
# Check if OpenMP is enabled
cmake output should show: "OpenMP support enabled"

# Check if SIMD is enabled
cmake output should show: "SSE2 support enabled"

# Verify thread count
echo $OMP_NUM_THREADS  # Should be > 1
```

**Solutions**:
- Rebuild with OpenMP: `find_package(OpenMP REQUIRED)`
- Enable SSE2: Verify compiler supports `-msse2`
- Set thread count: `export OMP_NUM_THREADS=4`

### Issue: High memory usage

**Diagnosis**:
- Check image resolution and channel count
- Monitor temporary allocations
- Verify memory pool behavior

**Solutions**:
- Process smaller batches
- Use grayscale instead of RGB when possible
- Clear processed results promptly

### Issue: Inconsistent timing

**Diagnosis**:
- Cold cache vs warm cache
- System load
- Thermal throttling

**Solutions**:
- Run benchmarks multiple times
- Use `benchmark_comprehensive` for consistent measurements
- Close background applications

## Benchmark Reproduction

To reproduce performance measurements:

```bash
# Build with Release configuration
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j4

# Run comprehensive benchmarks
./benchmark_comprehensive

# Or run individual filter benchmarks
./benchmark_gaussian_blur
./benchmark_sobel
./benchmark_canny
# ... etc
```

**Environment**:
- CPU: Modern x86_64 processor with SSE2
- Threads: 4-8 recommended
- Memory: 2GB+ available
- OS: Linux/macOS/Windows

## References

- **API Documentation**: `docs/html/index.html`
- **Usage Examples**: `examples/README.md`
- **Test Coverage**: `docs/coverage/index.html`
- **Source Code**: `library/src/filters/`

---

*Last updated: 2025-11-03*
*Library version: 0.1.0*
