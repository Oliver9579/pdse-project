/**
 * @file AccountFactory.hpp
 * @brief Creates accounts without the caller knowing the concrete classes.
 */
#pragma once

#include <memory>
#include <string>

#include "bank/Account.hpp"

namespace bank {

/** @brief Default parameters of the accounts created by AccountFactory. */
struct AccountDefaults {
  Money checkingOverdraft = euros(500);  ///< Overdraft limit of new checking accounts
  double savingsInterestPercent = 3.0;   ///< Annual interest rate of new savings accounts
};

/**
 * @brief Design pattern: **Factory**. Creates checking and savings accounts.
 *
 * The rest of the program asks for "a savings account" and gets back an
 * Account pointer; only this class knows the concrete subclasses and how
 * to configure them. Benefits:
 *  - clients depend on the abstraction (Account), not on concrete classes
 *    (Dependency Inversion Principle),
 *  - object creation and its default parameters live in one place,
 *  - adding a new account type touches the factory, not every caller.
 */
class AccountFactory {
 public:
  /**
   * @brief Creates a factory.
   * @param defaults Settings applied to every account it creates.
   */
  explicit AccountFactory(AccountDefaults defaults = {}) : defaults_(defaults) {}

  /**
   * @brief Creates a new account.
   * @param type The kind of account.
   * @param id Unique account id.
   * @param owner Name of the account holder.
   * @return The new, active account with a zero balance.
   * @throws BankError if @p id or @p owner is empty.
   */
  std::unique_ptr<Account> create(AccountType type, std::string id, std::string owner) const;

  /**
   * @brief Creates a new account, with the type given as text (e.g. from user input).
   * @param type "checking" or "savings".
   * @param id Unique account id.
   * @param owner Name of the account holder.
   * @return The new, active account with a zero balance.
   * @throws BankError if @p type is unknown, or @p id or @p owner is empty.
   */
  std::unique_ptr<Account> create(const std::string& type, std::string id, std::string owner) const;

  /**
   * @brief Converts text to an account type.
   * @param type "checking" or "savings".
   * @return The matching AccountType.
   * @throws BankError for any other text.
   */
  static AccountType parseType(const std::string& type);

  /**
   * @brief The settings used for new accounts.
   * @return The defaults given to the constructor.
   */
  const AccountDefaults& defaults() const { return defaults_; }

 private:
  AccountDefaults defaults_;
};

}  // namespace bank
