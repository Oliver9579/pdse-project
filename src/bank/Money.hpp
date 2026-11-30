/**
 * @file Money.hpp
 * @brief Exact money amounts stored as integer cents.
 */
#pragma once

#include <string>

namespace bank {

/**
 * @brief An amount of money, stored as a whole number of cents.
 *
 * Money is never stored in a `double`: in floating point 0.1 + 0.2 != 0.3,
 * and such rounding errors must not appear in account balances. Storing
 * integer cents makes every addition and subtraction exact.
 *
 * Money is a small value type: it is cheap to copy and is passed by value.
 */
class Money {
 public:
  /** @brief Creates a zero amount (0.00). */
  constexpr Money() = default;

  /**
   * @brief Creates an amount from a number of cents.
   * @param cents Amount in cents, may be negative (e.g. 1250 for 12.50).
   * @return The amount.
   */
  static constexpr Money fromCents(long long cents) { return Money(cents); }

  /**
   * @brief Parses a decimal amount.
   *
   * Accepted forms: "12", "12.5", "12.50", "-3.07", "+1.00".
   * @param text The text to parse.
   * @return The parsed amount.
   * @throws InvalidAmount if the text is empty, malformed, has more than two
   *         decimals (fractions of a cent) or is unreasonably large.
   */
  static Money parse(const std::string& text);

  /**
   * @brief The amount in cents.
   * @return Number of cents, negative for negative amounts.
   */
  constexpr long long cents() const { return cents_; }

  /**
   * @brief Checks whether the amount is greater than zero.
   * @return true if the amount is > 0.00.
   */
  constexpr bool isPositive() const { return cents_ > 0; }

  /**
   * @brief Checks whether the amount is less than zero.
   * @return true if the amount is < 0.00.
   */
  constexpr bool isNegative() const { return cents_ < 0; }

  /**
   * @brief Formats the amount with exactly two decimals.
   * @return For example "1234.56", "0.05" or "-0.05".
   */
  std::string toString() const;

  /**
   * @brief Adds two amounts.
   * @param o The other amount.
   * @return The sum.
   */
  constexpr Money operator+(Money o) const { return Money(cents_ + o.cents_); }

  /**
   * @brief Subtracts an amount.
   * @param o The amount to subtract.
   * @return The difference.
   */
  constexpr Money operator-(Money o) const { return Money(cents_ - o.cents_); }

  /**
   * @brief Negates the amount.
   * @return The amount with the opposite sign.
   */
  constexpr Money operator-() const { return Money(-cents_); }

  /**
   * @brief Adds an amount to this one.
   * @param o The amount to add.
   * @return Reference to this amount.
   */
  Money& operator+=(Money o) {
    cents_ += o.cents_;
    return *this;
  }

  /**
   * @brief Subtracts an amount from this one.
   * @param o The amount to subtract.
   * @return Reference to this amount.
   */
  Money& operator-=(Money o) {
    cents_ -= o.cents_;
    return *this;
  }

  /**
   * @brief Checks whether this amount is equal to another one.
   * @param o The amount to compare with.
   * @return true if this == @p o.
   */
  constexpr bool operator==(Money o) const { return cents_ == o.cents_; }

  /**
   * @brief Checks whether this amount is not equal to another one.
   * @param o The amount to compare with.
   * @return true if this != @p o.
   */
  constexpr bool operator!=(Money o) const { return cents_ != o.cents_; }

  /**
   * @brief Checks whether this amount is less than another one.
   * @param o The amount to compare with.
   * @return true if this < @p o.
   */
  constexpr bool operator<(Money o) const { return cents_ < o.cents_; }

  /**
   * @brief Checks whether this amount is less than or equal to another one.
   * @param o The amount to compare with.
   * @return true if this <= @p o.
   */
  constexpr bool operator<=(Money o) const { return cents_ <= o.cents_; }

  /**
   * @brief Checks whether this amount is greater than another one.
   * @param o The amount to compare with.
   * @return true if this > @p o.
   */
  constexpr bool operator>(Money o) const { return cents_ > o.cents_; }

  /**
   * @brief Checks whether this amount is greater than or equal to another one.
   * @param o The amount to compare with.
   * @return true if this >= @p o.
   */
  constexpr bool operator>=(Money o) const { return cents_ >= o.cents_; }

 private:
  constexpr explicit Money(long long cents) : cents_(cents) {}
  long long cents_ = 0;  ///< The amount in cents.
};

/**
 * @brief Convenience helper to write amounts in code and tests.
 *
 * `euros(12, 50)` is 12.50 and `euros(-3, 7)` is -3.07.
 * @param whole The whole euros, may be negative.
 * @param cents The cents (0-99), taken with the sign of @p whole.
 * @return The amount.
 */
constexpr Money euros(long long whole, long long cents = 0) {
  return Money::fromCents(whole * 100 + (whole < 0 ? -cents : cents));
}

}  // namespace bank
