/**
 * @file AccountState.hpp
 * @brief The states of an account: Active, Frozen, Closed (State pattern).
 */
#pragma once

#include <string>

#include "bank/Money.hpp"

namespace bank {

class Account;

/**
 * @brief Design pattern: **State**. Base class of the account states.
 *
 * What an account may do depends on its state:
 *
 * | operation | Active        | Frozen        | Closed |
 * |-----------|---------------|---------------|--------|
 * | deposit   | yes           | yes           | no     |
 * | withdraw  | yes           | no            | no     |
 * | freeze    | -> Frozen     | no            | no     |
 * | unfreeze  | no            | -> Active     | no     |
 * | close     | -> Closed (*) | -> Closed (*) | no     |
 *
 * (*) only when the balance is exactly zero.
 *
 * Instead of `if (frozen) ... else if (closed) ...` in every Account method,
 * each state is a class and Account forwards the request to its current
 * state object. Adding a new state (e.g. "Dormant") means adding a class,
 * not editing every method (Open-Closed Principle).
 *
 * The base class rejects every operation with InvalidOperation; each state
 * overrides only what it allows. States hold no data, so a single shared
 * instance of each is used by all accounts.
 */
class AccountState {
 public:
  /** @brief Default constructor. */
  AccountState() = default;
  /** @brief Virtual destructor: states are used through base class references. */
  virtual ~AccountState() = default;

  /** @name Not copyable or movable
   *  @brief There is exactly one shared instance of each state.
   */
  ///@{
  AccountState(const AccountState&) = delete;
  AccountState& operator=(const AccountState&) = delete;
  AccountState(AccountState&&) = delete;
  AccountState& operator=(AccountState&&) = delete;
  ///@}

  /**
   * @brief The name of the state, used in messages and output.
   * @return "active", "frozen" or "closed".
   */
  virtual std::string name() const = 0;

  /**
   * @brief Handles a deposit. The amount has already been checked to be positive.
   * @param account The account to deposit to.
   * @param amount The amount.
   * @throws InvalidOperation by default (when the state does not allow it).
   */
  virtual void deposit(Account& account, Money amount) const;

  /**
   * @brief Handles a withdrawal. The amount has already been checked to be positive.
   * @param account The account to withdraw from.
   * @param amount The amount.
   * @throws InvalidOperation by default (when the state does not allow it).
   */
  virtual void withdraw(Account& account, Money amount) const;

  /**
   * @brief Handles a freeze request.
   * @param account The account to freeze.
   * @throws InvalidOperation by default (when the state does not allow it).
   */
  virtual void freeze(Account& account) const;

  /**
   * @brief Handles an unfreeze request.
   * @param account The account to unfreeze.
   * @throws InvalidOperation by default (when the state does not allow it).
   */
  virtual void unfreeze(Account& account) const;

  /**
   * @brief Handles a close request.
   * @param account The account to close.
   * @throws InvalidOperation by default (when the state does not allow it).
   */
  virtual void close(Account& account) const;

 protected:
  /**
   * @brief Adds money to the balance. Only states may change the balance.
   * @param account The account.
   * @param amount The amount to add.
   */
  static void credit(Account& account, Money amount);

  /**
   * @brief Takes money from the balance. Only states may change the balance.
   * @param account The account.
   * @param amount The amount to take.
   */
  static void debit(Account& account, Money amount);

  /**
   * @brief Switches the account to another state.
   * @param account The account.
   * @param next The new state.
   */
  static void changeState(Account& account, const AccountState& next);

  /**
   * @brief Rejects an operation that is not allowed in this state.
   * @param account The account.
   * @param operation The name of the operation, e.g. "withdraw".
   * @throws InvalidOperation always, e.g. "Cannot withdraw: account ACC-0001 is frozen".
   */
  [[noreturn]] void reject(const Account& account, const std::string& operation) const;
};

/** @brief Normal state: every operation is allowed. */
class ActiveState final : public AccountState {
 public:
  /**
   * @brief The single shared instance.
   * @return The ActiveState object.
   */
  static const ActiveState& instance();

  /**
   * @brief The name of the state.
   * @return "active".
   */
  std::string name() const override { return "active"; }

  /**
   * @brief Adds the amount to the balance.
   * @param account The account.
   * @param amount The amount.
   */
  void deposit(Account& account, Money amount) const override;

  /**
   * @brief Takes the amount from the balance if the funds allow it.
   * @param account The account.
   * @param amount The amount.
   * @throws InsufficientFunds if @p amount is more than Account::availableFunds().
   */
  void withdraw(Account& account, Money amount) const override;

  /**
   * @brief Switches to FrozenState.
   * @param account The account.
   */
  void freeze(Account& account) const override;

  /**
   * @brief Switches to ClosedState.
   * @param account The account.
   * @throws InvalidOperation if the balance is not zero.
   */
  void close(Account& account) const override;
};

/** @brief Frozen account: money can come in, but not go out. */
class FrozenState final : public AccountState {
 public:
  /**
   * @brief The single shared instance.
   * @return The FrozenState object.
   */
  static const FrozenState& instance();

  /**
   * @brief The name of the state.
   * @return "frozen".
   */
  std::string name() const override { return "frozen"; }

  /**
   * @brief Adds the amount to the balance: incoming money still arrives.
   * @param account The account.
   * @param amount The amount.
   */
  void deposit(Account& account, Money amount) const override;

  /**
   * @brief Switches back to ActiveState.
   * @param account The account.
   */
  void unfreeze(Account& account) const override;

  /**
   * @brief Switches to ClosedState.
   * @param account The account.
   * @throws InvalidOperation if the balance is not zero.
   */
  void close(Account& account) const override;
};

/** @brief Closed account: every operation is rejected (base class behaviour). */
class ClosedState final : public AccountState {
 public:
  /**
   * @brief The single shared instance.
   * @return The ClosedState object.
   */
  static const ClosedState& instance();

  /**
   * @brief The name of the state.
   * @return "closed".
   */
  std::string name() const override { return "closed"; }
};

}  // namespace bank
