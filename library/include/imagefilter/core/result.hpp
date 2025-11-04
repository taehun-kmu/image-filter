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

#ifndef IMAGEFILTER__CORE__RESULT_HPP_
#define IMAGEFILTER__CORE__RESULT_HPP_

#include <cstdint>
#include <string>
#include <string_view>
#include <variant>

namespace imagefilter::core {

/**
 * @brief Error codes for all library operations.
 */
enum class ErrorCode : uint32_t {
  kSuccess = 0,
  kInvalidArgument = 1,
  kFileNotFound = 2,
  kFileReadError = 3,
  kFileWriteError = 4,
  kUnsupportedFormat = 5,
  kMemoryAllocationFailed = 6,
  kInvalidImageDimensions = 7,
  kOperationFailed = 8,
  kUnknownError = 9,
};

/**
 * @brief Error class containing code, message, and source location.
 *
 * Represents an error with descriptive information and source context.
 * Used by Result<T> to communicate failures without exceptions.
 */
class Error {
 public:
  /**
   * @brief Construct an Error with code and message.
   * @param code The error code.
   * @param message A descriptive error message.
   * @param source_file The file where error occurred (optional).
   * @param source_line The line where error occurred (optional).
   */
  explicit Error(
      ErrorCode code,
      std::string_view message = "",
      std::string_view source_file = "",
      uint32_t source_line = 0
  ) noexcept
      : code_(code),
        message_(message),
        source_file_(source_file),
        source_line_(source_line) {}

  // Copy and move constructors/assignment (default)
  Error(const Error&) = default;
  Error& operator=(const Error&) = default;
  Error(Error&&) noexcept = default;
  Error& operator=(Error&&) noexcept = default;

  ~Error() = default;

  /// Get the error code.
  ErrorCode code() const noexcept { return code_; }

  /// Get the error message.
  std::string_view message() const noexcept { return message_; }

  /// Get the source file.
  std::string_view source_file() const noexcept { return source_file_; }

  /// Get the source line number.
  uint32_t source_line() const noexcept { return source_line_; }

  /// Check equality.
  bool operator==(const Error& other) const noexcept {
    return code_ == other.code_;
  }

  /// Check inequality.
  bool operator!=(const Error& other) const noexcept {
    return !(*this == other);
  }

 private:
  ErrorCode code_;
  std::string message_;
  std::string source_file_;
  uint32_t source_line_;
};

/**
 * @brief Result<T> type for exception-free error propagation.
 *
 * Represents either a success value of type T or an Error.
 * Provides has_value(), value(), and error() accessors for safe access.
 *
 * @tparam T The success value type.
 */
template <typename T>
class Result {
 public:
  /**
   * @brief Construct a Result with a success value.
   * @param value The success value.
   */
  explicit Result(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
      : data_(std::move(value)) {}

  /**
   * @brief Construct a Result with an error.
   * @param error The error.
   */
  explicit Result(Error error) noexcept : data_(std::move(error)) {}

  // Copy and move constructors/assignment
  Result(const Result& other) noexcept(
      std::is_nothrow_copy_constructible_v<T>
  ) = default;

  Result& operator=(const Result& other) noexcept(
      std::is_nothrow_copy_assignable_v<T>
  ) = default;

  Result(Result&& other) noexcept(
      std::is_nothrow_move_constructible_v<T>
  ) = default;

  Result& operator=(Result&& other) noexcept(
      std::is_nothrow_move_assignable_v<T>
  ) = default;

  ~Result() = default;

  /// Check if the Result contains a success value.
  bool has_value() const noexcept {
    return std::holds_alternative<T>(data_);
  }

  /// Get the success value (undefined behavior if Result contains error).
  const T& value() const& noexcept { return std::get<T>(data_); }

  /// Get the success value (undefined behavior if Result contains error).
  T& value() & noexcept { return std::get<T>(data_); }

  /// Get the success value (undefined behavior if Result contains error).
  T&& value() && noexcept { return std::get<T>(std::move(data_)); }

  /// Get the error (undefined behavior if Result contains success value).
  const Error& error() const& noexcept { return std::get<Error>(data_); }

  /// Get the error (undefined behavior if Result contains success value).
  Error& error() & noexcept { return std::get<Error>(data_); }

  /// Get the error (undefined behavior if Result contains success value).
  Error&& error() && noexcept { return std::get<Error>(std::move(data_)); }

 private:
  std::variant<T, Error> data_;
};

/**
 * @brief Result<void> specialization for operations that don't return a value.
 */
template <>
class Result<void> {
 public:
  /// Construct a Result<void> with success.
  Result() noexcept : has_error_(false), error_(ErrorCode::kSuccess) {}

  /// Construct a Result<void> with an error.
  explicit Result(Error error) noexcept
      : has_error_(true), error_(std::move(error)) {}

  // Copy and move constructors/assignment
  Result(const Result&) = default;
  Result& operator=(const Result&) = default;
  Result(Result&&) noexcept = default;
  Result& operator=(Result&&) noexcept = default;

  ~Result() = default;

  /// Check if the Result is successful (no error).
  bool has_value() const noexcept { return !has_error_; }

  /// Get the error (undefined behavior if Result is successful).
  const Error& error() const& noexcept { return error_; }

  /// Get the error (undefined behavior if Result is successful).
  Error& error() & noexcept { return error_; }

  /// Get the error (undefined behavior if Result is successful).
  Error&& error() && noexcept { return std::move(error_); }

 private:
  bool has_error_;
  Error error_;
};

}  // namespace imagefilter::core

#endif  // IMAGEFILTER__CORE__RESULT_HPP_
