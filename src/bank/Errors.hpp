/**
 * @file Errors.hpp
 * @brief Exception types of the bank domain.
 *
 * Every error thrown by the library derives from bank::BankError, so a
 * caller can handle all of them with a single `catch (const BankError&)`,
 * while tests and callers that care can catch the specific subclass.
 */
#pragma once

#include <stdexcept>
#include <string>

namespace bank {

/**
 * @brief Base class of all bank errors.
 *
 * Derives from std::runtime_error; what() returns a human readable message.
 */
class BankError : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/**
 * @brief An amount is not valid for the operation.
 *
 * Examples: a zero or negative deposit, a malformed amount string,
 * a negative overdraft limit.
 */
class InvalidAmount : public BankError {
 public:
  using BankError::BankError;
};

/** @brief A withdrawal would exceed the funds available on the account. */
class InsufficientFunds : public BankError {
 public:
  using BankError::BankError;
};

/**
 * @brief The operation is not allowed in the current account state.
 *
 * Examples: withdrawing from a frozen account, depositing to a closed one,
 * closing an account whose balance is not zero.
 */
class InvalidOperation : public BankError {
 public:
  using BankError::BankError;
};

/** @brief No account exists with the requested id. */
class AccountNotFound : public BankError {
 public:
  using BankError::BankError;
};

}  // namespace bank
