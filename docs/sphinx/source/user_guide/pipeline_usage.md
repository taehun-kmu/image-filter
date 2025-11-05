# Pipeline and Batch Processing Usage Guide

## Quick Start

### Basic Pipeline

```cpp
#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/box_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"

// Create a pipeline
imagefilter::core::Pipeline pipeline;
pipeline.addFilter(std::make_unique<imagefilter::filters::Grayscale>());
pipeline.addFilter(std::make_unique<imagefilter::filters::BoxBlur>(5));
pipeline.addFilter(std::make_unique<imagefilter::filters::Sharpen>());

// Apply to a single image
auto result = pipeline.apply(input_image);
if (result.has_value()) {
    imagefilter::core::Image output = std::move(result.value());
    // Use output image
} else {
    std::cerr << "Error: " << result.error().message() << "\n";
}
```

### Batch Processing

```cpp
#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/batch_result.hpp"

// Create pipeline
imagefilter::core::Pipeline pipeline;
pipeline.addFilter(std::make_unique<imagefilter::filters::Grayscale>());

// Process multiple images in parallel
std::vector<imagefilter::core::Image> images = loadImages();
auto batch_result = pipeline.applyBatch(images);

// Check results
std::cout << "Processed: " << batch_result.size() << " images\n";
std::cout << "Successful: " << batch_result.getSuccessfulCount() << "\n";
std::cout << "Failed: " << batch_result.getFailedCount() << "\n";

// Process successful results
for (size_t i = 0; i < batch_result.results.size(); ++i) {
    if (batch_result.results[i].has_value()) {
        saveImage(batch_result.results[i].value(), "output_" + std::to_string(i));
    }
}
```

## Common Patterns

### 1. Image Pre-processing Pipeline

```cpp
// Normalize and denoise images
Pipeline preprocessing;
preprocessing.addFilter(std::make_unique<BrightnessContrast>(0.0f, 1.0f));
preprocessing.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));

auto result = preprocessing.apply(raw_image);
```

### 2. Feature Extraction Pipeline

```cpp
// Extract edges for computer vision
Pipeline feature_extraction;
feature_extraction.addFilter(std::make_unique<Grayscale>());
feature_extraction.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));
feature_extraction.addFilter(std::make_unique<EdgeDetection>());

auto result = feature_extraction.apply(input);
```

### 3. Image Enhancement Pipeline

```cpp
// Enhance image quality
Pipeline enhancement;
enhancement.addFilter(std::make_unique<BrightnessContrast>(15.0f, 1.2f));
enhancement.addFilter(std::make_unique<Sharpen>());

auto result = enhancement.apply(input);
```

### 4. Batch Processing with Error Handling

```cpp
std::vector<Image> images = loadImages(filenames);
Pipeline pipeline;
pipeline.addFilter(std::make_unique<Grayscale>());
pipeline.addFilter(std::make_unique<BoxBlur>(5));

BatchResult<Image> results = pipeline.applyBatch(images);

// Log errors
if (results.hasErrors()) {
    for (size_t idx : results.getFailedIndices()) {
        std::cerr << "Failed to process image " << idx << ": "
                  << results.results[idx].error().message() << "\n";
    }
}

// Save successful results
for (size_t idx : results.getSuccessfulIndices()) {
    saveImage(results.results[idx].value(), output_filenames[idx]);
}
```

### 5. Fail-Fast Batch Processing

```cpp
// Stop processing on first error
auto results = pipeline.applyBatch(images, true);  // fail_fast = true

if (results.hasErrors()) {
    std::cerr << "Batch processing failed early\n";
    // Handle error...
}
```

## API Reference

### Pipeline Class

```cpp
class Pipeline {
public:
    // Add a filter to the pipeline
    void addFilter(std::unique_ptr<IFilter> filter);

    // Apply pipeline to single image
    Result<Image> apply(const Image& input) const;

    // Apply pipeline to multiple images in parallel
    BatchResult<Image> applyBatch(
        const std::vector<Image>& images,
        bool fail_fast = false
    ) const;

    // Get number of filters
    size_t size() const noexcept;

    // Check if pipeline is empty
    bool empty() const noexcept;
};
```

### BatchResult Structure

```cpp
template <typename T>
struct BatchResult {
    // Results for each input (success or error)
    std::vector<Result<T>> results;

    // Check if any errors occurred
    bool hasErrors() const noexcept;

    // Get counts
    size_t getSuccessfulCount() const noexcept;
    size_t getFailedCount() const noexcept;

    // Get indices of failed/successful operations
    std::vector<size_t> getFailedIndices() const;
    std::vector<size_t> getSuccessfulIndices() const;

    // Convenience checks
    bool allSucceeded() const noexcept;
    bool allFailed() const noexcept;
    size_t size() const noexcept;
    bool empty() const noexcept;
};
```

## Performance Tips

### 1. Batch Size Selection

```cpp
// Small images: larger batches (100+)
auto images = loadSmallImages();  // e.g., 64x64
auto results = pipeline.applyBatch(images);

// Large images: smaller batches (20-50)
auto large_images = loadLargeImages();  // e.g., 2048x2048
auto results = pipeline.applyBatch(large_images);
```

### 2. Pipeline Complexity

```cpp
// Simple pipelines: less benefit from parallelization
Pipeline simple;
simple.addFilter(std::make_unique<Grayscale>());

// Complex pipelines: more benefit from parallelization
Pipeline complex;
complex.addFilter(std::make_unique<GaussianBlur>(5, 2.0f));
complex.addFilter(std::make_unique<Sharpen>());
complex.addFilter(std::make_unique<BrightnessContrast>(10.0f, 1.1f));
// Parallel batch processing is more beneficial here
```

### 3. Memory Considerations

```cpp
// For very large images or limited memory:
// Process in smaller batches
const size_t batch_size = 10;
for (size_t i = 0; i < images.size(); i += batch_size) {
    size_t end = std::min(i + batch_size, images.size());
    std::vector<Image> batch(
        std::make_move_iterator(images.begin() + i),
        std::make_move_iterator(images.begin() + end)
    );

    auto results = pipeline.applyBatch(batch);
    processBatchResults(results);
}
```

## Error Handling Best Practices

### 1. Validate Pipeline Before Use

```cpp
if (pipeline.empty()) {
    std::cerr << "Error: Pipeline is empty\n";
    return;
}
```

### 2. Check Single Image Results

```cpp
auto result = pipeline.apply(image);
if (!result.has_value()) {
    switch (result.error().code()) {
        case ErrorCode::kInvalidArgument:
            std::cerr << "Invalid input image\n";
            break;
        case ErrorCode::kMemoryAllocationFailed:
            std::cerr << "Out of memory\n";
            break;
        case ErrorCode::kOperationFailed:
            std::cerr << "Filter operation failed\n";
            break;
        default:
            std::cerr << "Unknown error: " << result.error().message() << "\n";
    }
}
```

### 3. Handle Batch Partial Success

```cpp
auto results = pipeline.applyBatch(images);

if (results.hasErrors()) {
    // Process successful results
    for (size_t idx : results.getSuccessfulIndices()) {
        processImage(results.results[idx].value());
    }

    // Log or retry failed results
    for (size_t idx : results.getFailedIndices()) {
        logError(idx, results.results[idx].error());
        // Optionally retry with different pipeline
    }
}
```

## Thread Safety

### Pipeline is Thread-Safe for Read Operations

```cpp
// Multiple threads can apply the same pipeline concurrently
Pipeline pipeline;
pipeline.addFilter(std::make_unique<Grayscale>());

#pragma omp parallel for
for (int i = 0; i < images.size(); ++i) {
    auto result = pipeline.apply(images[i]);
    // Process result...
}
```

### Avoid Modifying Pipeline During Use

```cpp
// BAD: Don't add filters while pipeline is being used
#pragma omp parallel sections
{
    #pragma omp section
    {
        auto result = pipeline.apply(image1);  // Reading
    }

    #pragma omp section
    {
        pipeline.addFilter(std::make_unique<Blur>());  // Writing - UNSAFE!
    }
}

// GOOD: Construct pipeline before parallel use
Pipeline pipeline;
pipeline.addFilter(std::make_unique<Grayscale>());
pipeline.addFilter(std::make_unique<BoxBlur>(5));
// Now pipeline is immutable and safe for concurrent apply() calls
```

## Complete Example

```cpp
#include <iostream>
#include <vector>
#include "imagefilter/core/pipeline.hpp"
#include "imagefilter/core/batch_result.hpp"
#include "imagefilter/filters/grayscale.hpp"
#include "imagefilter/filters/gaussian_blur.hpp"
#include "imagefilter/filters/sharpen.hpp"

int main() {
    using namespace imagefilter::core;
    using namespace imagefilter::filters;

    // Create processing pipeline
    Pipeline pipeline;
    pipeline.addFilter(std::make_unique<Grayscale>());
    pipeline.addFilter(std::make_unique<GaussianBlur>(5, 1.5f));
    pipeline.addFilter(std::make_unique<Sharpen>());

    // Load images (example function)
    std::vector<Image> images = loadImagesFromDirectory("input/");

    std::cout << "Processing " << images.size() << " images...\n";

    // Process all images in parallel
    auto results = pipeline.applyBatch(images);

    // Report results
    std::cout << "Results:\n";
    std::cout << "  Successful: " << results.getSuccessfulCount() << "\n";
    std::cout << "  Failed: " << results.getFailedCount() << "\n";

    // Save successful results
    size_t saved = 0;
    for (size_t idx : results.getSuccessfulIndices()) {
        std::string filename = "output/processed_" + std::to_string(idx) + ".png";
        if (saveImage(results.results[idx].value(), filename)) {
            ++saved;
        }
    }

    std::cout << "Saved " << saved << " images to output/\n";

    // Report errors
    if (results.hasErrors()) {
        std::cerr << "\nErrors occurred:\n";
        for (size_t idx : results.getFailedIndices()) {
            std::cerr << "  Image " << idx << ": "
                      << results.results[idx].error().message() << "\n";
        }
    }

    return results.hasErrors() ? 1 : 0;
}
```

## Troubleshooting

### Pipeline Returns Error on Empty Input

```cpp
// Ensure image is valid before applying pipeline
if (image.empty()) {
    std::cerr << "Cannot process empty image\n";
} else {
    auto result = pipeline.apply(image);
}
```

### Batch Processing Slower Than Expected

- Check CPU core count: `export OMP_NUM_THREADS=N`
- Verify OpenMP is enabled in build
- Use larger batch sizes for small images
- Profile individual filter performance

### High Memory Usage

- Process images in smaller batches
- Consider image size (larger images use more memory)
- Each thread needs working memory for intermediate results

### Inconsistent Results

- Ensure filters are thread-safe (IFilter requirement)
- Avoid mutable shared state in custom filters
- Check for race conditions in filter implementations

## Advanced Usage

### Custom Filter in Pipeline

```cpp
class MyCustomFilter : public IFilter {
public:
    Result<Image> apply(const Image& input) const override {
        // Thread-safe implementation
        auto output = Image::Create(input.width(), input.height(), input.channels());
        if (!output.has_value()) {
            return output;
        }

        // Process image...

        return output;
    }
};

Pipeline pipeline;
pipeline.addFilter(std::make_unique<MyCustomFilter>());
```

### Pipeline Composition

```cpp
// Create reusable pipeline stages
Pipeline preprocessing;
preprocessing.addFilter(std::make_unique<Grayscale>());
preprocessing.addFilter(std::make_unique<GaussianBlur>(3, 1.0f));

Pipeline enhancement;
enhancement.addFilter(std::make_unique<Sharpen>());
enhancement.addFilter(std::make_unique<BrightnessContrast>(10.0f, 1.1f));

// Note: Currently, you need to create a new pipeline to combine stages
// Future: Could add pipeline merging functionality if needed
```

## See Also

- [IFilter Interface Documentation](../library/include/imagefilter/core/ifilter.hpp)
- [Image Class Documentation](../library/include/imagefilter/core/image.hpp)
- [Result Type Documentation](../library/include/imagefilter/core/result.hpp)
- [Available Filters](../library/include/imagefilter/filters/)
