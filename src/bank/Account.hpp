/**
 * @file Account.hpp
 * @brief Bank accounts: the common base class and the two account types.
 */
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "bank/AccountObserver.hpp"
#include "bank/AccountState.hpp"
#include "bank/Money.hpp"

namespace bank {

/** @brief The kinds of account the bank offers. */
enum class AccountType {
  Checking,  ///< Everyday account with an overdraft limit (CheckingAccount)
  Savings    ///< Interest-earning account that cannot go below zero (SavingsAccount)
};

/**
 * @brief Converts an account type to text.
 * @param type The account type.
 * @return "checking" or "savings".
 */
std::string toString(AccountType type);

/**
 * @brief Base class of all accounts.
 *
 * Holds what every account has (id, owner, balance, state). Subclasses only
 * decide how much money is available for a withdrawal (availableFunds()).
 *
 * What is allowed at all (deposit, withdraw, freeze, ...) is decided by the
 * current AccountState, to which every operation is forwarded (**State**
 * pattern). After every successful operation the registered observers are
 * notified (**Observer** pattern, the account is the *subject*).
 *
 * An account is a unique entity, so it can be neither copied nor moved.
 */
class Account {
 public:
  /**
   * @brief Creates an active account with a zero balance.
   * @param id Unique account id, e.g. "ACC-0001".
   * @param owner Name of the account holder.
   * @throws BankError if @p id or @p owner is empty.
   */
  Account(std::string id, std::string owner);

  /** @brief Virtual destructor: accounts are deleted through Account pointers. */
  virtual ~Account() = default;

  /** @name Not copyable or movable
   *  @brief An account is a unique entity and must not be duplicated by accident.
   */
  ///@{
  Account(const Account&) = delete;
  Account& operator=(const Account&) = delete;
  Account(Account&&) = delete;
  Account& operator=(Account&&) = delete;
  ///@}

  /**
   * @brief The unique id of the account.
   * @return For example "ACC-0001".
   */
  const std::string& id() const { return id_; }

  /**
   * @brief The name of the account holder.
   * @return The owner's name.
   */
  const std::string& owner() const { return owner_; }

  /**
   * @brief The current balance.
   * @return The balance; negative when a checking account uses its overdraft.
   */
  Money balance() const { return balance_; }

  /**
   * @brief The kind of the account.
   * @return AccountType::Checking or AccountType::Savings.
   */
  virtual AccountType type() const = 0;

  /**
   * @brief The most that can be withdrawn right now (ignoring the state).
   * @return The available funds.
   */
  virtual Money availableFunds() const = 0;

  /**
   * @brief Adds money to the account.
   * @param amount The amount to deposit, must be positive.
   * @throws InvalidAmount if @p amount is zero or negative.
   * @throws InvalidOperation if the current state does not accept deposits (closed).
   */
  void deposit(Money amount);

  /**
   * @brief Takes money out of the account.
   * @param amount The amount to withdraw, must be positive.
   * @throws InvalidAmount if @p amount is zero or negative.
   * @throws InsufficientFunds if @p amount is more than availableFunds().
   * @throws InvalidOperation if the account is frozen or closed.
   */
  void withdraw(Money amount);

  /**
   * @brief Blocks withdrawals, e.g. on suspected fraud. Deposits still arrive.
   * @throws InvalidOperation unless the account is active.
   */
  void freeze();

  /**
   * @brief Lifts a freeze, the account becomes active again.
   * @throws InvalidOperation unless the account is frozen.
   */
  void unfreeze();

  /**
   * @brief Closes the account for good.
   * @throws InvalidOperation if the balance is not zero or the account is already closed.
   */
  void close();

  /**
   * @brief The current state object.
   * @return ActiveState, FrozenState or ClosedState.
   */
  const AccountState& state() const { return *state_; }

  /**
   * @brief The name of the current state.
   * @return "active", "frozen" or "closed".
   */
  std::string stateName() const { return state_->name(); }

  /**
   * @brief Registers an observer that is notified after every successful operation.
   *
   * The account only keeps a weak reference: it does not keep the observer
   * alive, and destroyed observers are skipped, so no dangling pointer is used.
   * @param observer The observer; nullptr is ignored.
   */
  void addObserver(const std::shared_ptr<AccountObserver>& observer);

  /**
   * @brief Unregisters an observer (and drops observers that no longer exist).
   * @param observer The observer to remove.
   */
  void removeObserver(const std::shared_ptr<AccountObserver>& observer);

  /**
   * @brief Number of registered observers that are still alive.
   * @return The number of live observers.
   */
  std::size_t observerCount() const;

 private:
  /**
   * @brief Sends an event to all live observers.
   * @param type What happened.
   * @param amount The amount involved (zero for state changes).
   * @param detail Extra text, e.g. "active -> frozen".
   */
  void notify(EventType type, Money amount, const std::string& detail = {});

  friend class AccountState;  // only states change balance_ and state_

  std::string id_;
  std::string owner_;
  Money balance_;
  const AccountState* state_ = &ActiveState::instance();
  std::vector<std::weak_ptr<AccountObserver>> observers_;
};

/**
 * @brief Everyday account that may go below zero, down to an overdraft limit.
 */
class CheckingAccount final : public Account {
 public:
  /**
   * @brief Creates an active checking account with a zero balance.
   * @param id Unique account id.
   * @param owner Name of the account holder.
   * @param overdraftLimit How far the balance may go below zero.
   * @throws InvalidAmount if @p overdraftLimit is negative.
   * @throws BankError if @p id or @p owner is empty.
   */
  CheckingAccount(std::string id, std::string owner, Money overdraftLimit);

  /**
   * @brief The kind of the account.
   * @return AccountType::Checking.
   */
  AccountType type() const override { return AccountType::Checking; }

  /**
   * @brief Balance plus overdraft limit.
   * @return The available funds.
   */
  Money availableFunds() const override { return balance() + overdraftLimit_; }

  /**
   * @brief How far the balance may go below zero.
   * @return The overdraft limit.
   */
  Money overdraftLimit() const { return overdraftLimit_; }

 private:
  Money overdraftLimit_;
};

/**
 * @brief Account that earns interest and can never go below zero.
 */
class SavingsAccount final : public Account {
 public:
  /**
   * @brief Creates an active savings account with a zero balance.
   * @param id Unique account id.
   * @param owner Name of the account holder.
   * @param annualInterestPercent Yearly interest rate in percent, 0-100.
   * @throws BankError if the rate is outside 0-100, or @p id or @p owner is empty.
   */
  SavingsAccount(std::string id, std::string owner, double annualInterestPercent);

  /**
   * @brief The kind of the account.
   * @return AccountType::Savings.
   */
  AccountType type() const override { return AccountType::Savings; }

  /**
   * @brief Only the balance itself: a savings account has no overdraft.
   * @return The available funds.
   */
  Money availableFunds() const override { return balance(); }

  /**
   * @brief The yearly interest rate.
   * @return The rate in percent, e.g. 3.0.
   */
  double annualInterestPercent() const { return annualInterestPercent_; }

  /**
   * @brief Interest for one month on the current balance.
   * @return balance * rate / 12, rounded to the cent; zero if the balance is not positive.
   */
  Money monthlyInterest() const;

 private:
  double annualInterestPercent_;
};

}  // namespace bank
