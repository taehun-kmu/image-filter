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

#include "imagefilter/core/result.hpp"

using namespace imagefilter::core;

// ===== Error Tests =====

TEST_CASE("Error construction with code only", "[result][error]") {
  // Arrange & Act
  Error error(ErrorCode::kInvalidArgument);

  // Assert
  REQUIRE(error.code() == ErrorCode::kInvalidArgument);
  REQUIRE(error.message().empty());
  REQUIRE(error.source_file().empty());
  REQUIRE(error.source_line() == 0);
}

TEST_CASE("Error construction with code and message", "[result][error]") {
  // Arrange & Act
  Error error(ErrorCode::kFileNotFound, "File not found");

  // Assert
  REQUIRE(error.code() == ErrorCode::kFileNotFound);
  REQUIRE(error.message() == "File not found");
  REQUIRE(error.source_file().empty());
  REQUIRE(error.source_line() == 0);
}

TEST_CASE("Error construction with all fields", "[result][error]") {
  // Arrange & Act
  Error error(
      ErrorCode::kOperationFailed,
      "Operation failed",
      "test_file.cpp",
      42
  );

  // Assert
  REQUIRE(error.code() == ErrorCode::kOperationFailed);
  REQUIRE(error.message() == "Operation failed");
  REQUIRE(error.source_file() == "test_file.cpp");
  REQUIRE(error.source_line() == 42);
}

TEST_CASE("Error equality comparison", "[result][error]") {
  // Arrange
  Error error1(ErrorCode::kInvalidArgument);
  Error error2(ErrorCode::kInvalidArgument);
  Error error3(ErrorCode::kFileNotFound);

  // Assert
  REQUIRE(error1 == error2);
  REQUIRE(!(error1 != error2));
  REQUIRE(error1 != error3);
  REQUIRE(!(error1 == error3));
}

TEST_CASE("Error copy construction", "[result][error]") {
  // Arrange
  Error original(ErrorCode::kMemoryAllocationFailed, "OOM");

  // Act
  Error copy = original;

  // Assert
  REQUIRE(copy.code() == original.code());
  REQUIRE(copy.message() == original.message());
}

TEST_CASE("Error move construction", "[result][error]") {
  // Arrange
  Error original(ErrorCode::kMemoryAllocationFailed, "OOM");

  // Act
  Error moved = std::move(original);

  // Assert
  REQUIRE(moved.code() == ErrorCode::kMemoryAllocationFailed);
  REQUIRE(moved.message() == "OOM");
}

// ===== Result<T> Tests =====

TEST_CASE("Result<int> construction with success value", "[result]") {
  // Arrange & Act
  Result<int> result(42);

  // Assert
  REQUIRE(result.has_value());
  REQUIRE(result.value() == 42);
}

TEST_CASE("Result<int> construction with error", "[result]") {
  // Arrange & Act
  Error error(ErrorCode::kInvalidArgument, "Bad value");
  Result<int> result(error);

  // Assert
  REQUIRE(!result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kInvalidArgument);
  REQUIRE(result.error().message() == "Bad value");
}

TEST_CASE("Result<T> move semantics for success value", "[result]") {
  // Arrange
  Result<int> original(42);

  // Act
  Result<int> moved = std::move(original);

  // Assert
  REQUIRE(moved.has_value());
  REQUIRE(moved.value() == 42);
}

TEST_CASE("Result<T> move semantics for error", "[result]") {
  // Arrange
  Error error(ErrorCode::kFileNotFound, "File missing");
  Result<int> original(error);

  // Act
  Result<int> moved = std::move(original);

  // Assert
  REQUIRE(!moved.has_value());
  REQUIRE(moved.error().code() == ErrorCode::kFileNotFound);
}

TEST_CASE("Result<T> copy construction with value", "[result]") {
  // Arrange
  Result<int> original(99);

  // Act
  Result<int> copy = original;

  // Assert
  REQUIRE(copy.has_value());
  REQUIRE(copy.value() == 99);
}

TEST_CASE("Result<T> copy construction with error", "[result]") {
  // Arrange
  Error error(ErrorCode::kOperationFailed);
  Result<int> original(error);

  // Act
  Result<int> copy = original;

  // Assert
  REQUIRE(!copy.has_value());
  REQUIRE(copy.error().code() == ErrorCode::kOperationFailed);
}

TEST_CASE("Result<string> with string type", "[result]") {
  // Arrange & Act
  std::string msg = "Hello";
  Result<std::string> result(msg);

  // Assert
  REQUIRE(result.has_value());
  REQUIRE(result.value() == "Hello");
}

TEST_CASE("Result<string> move semantics", "[result]") {
  // Arrange & Act
  Result<std::string> result(std::string("World"));

  // Assert
  REQUIRE(result.has_value());
  REQUIRE(result.value() == "World");
}

TEST_CASE("Result<T> const reference value accessor", "[result]") {
  // Arrange
  const Result<int> result(42);

  // Act & Assert
  REQUIRE(result.has_value());
  REQUIRE(result.value() == 42);
}

TEST_CASE("Result<T> non-const reference value accessor", "[result]") {
  // Arrange
  Result<int> result(42);

  // Act
  result.value() = 100;

  // Assert
  REQUIRE(result.value() == 100);
}

TEST_CASE("Result<T> rvalue reference value accessor", "[result]") {
  // Arrange
  Result<int> result(42);

  // Act
  int value = std::move(result).value();

  // Assert
  REQUIRE(value == 42);
}

// ===== Result<void> Tests =====

TEST_CASE("Result<void> construction for success", "[result][void]") {
  // Arrange & Act
  Result<void> result;

  // Assert
  REQUIRE(result.has_value());
}

TEST_CASE("Result<void> construction with error", "[result][void]") {
  // Arrange & Act
  Error error(ErrorCode::kOperationFailed, "Operation failed");
  Result<void> result(error);

  // Assert
  REQUIRE(!result.has_value());
  REQUIRE(result.error().code() == ErrorCode::kOperationFailed);
}

TEST_CASE("Result<void> move semantics", "[result][void]") {
  // Arrange
  Error error(ErrorCode::kFileReadError, "Read failed");
  Result<void> original(error);

  // Act
  Result<void> moved = std::move(original);

  // Assert
  REQUIRE(!moved.has_value());
  REQUIRE(moved.error().code() == ErrorCode::kFileReadError);
}

TEST_CASE("Result<void> copy construction", "[result][void]") {
  // Arrange
  Error error(ErrorCode::kFileWriteError);
  Result<void> original(error);

  // Act
  Result<void> copy = original;

  // Assert
  REQUIRE(!copy.has_value());
  REQUIRE(copy.error().code() == ErrorCode::kFileWriteError);
}

TEST_CASE("Result<void> const error accessor", "[result][void]") {
  // Arrange
  Error error(ErrorCode::kUnsupportedFormat, "Format not supported");
  const Result<void> result(error);

  // Act & Assert
  REQUIRE(!result.has_value());
  REQUIRE(result.error().message() == "Format not supported");
}
