/**
 * @file Bank.hpp
 * @brief The bank: owns the accounts and runs transactions through commands.
 */
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "bank/Account.hpp"
#include "bank/AccountFactory.hpp"
#include "bank/AccountObserver.hpp"
#include "bank/Command.hpp"

namespace bank {

/**
 * @brief Simple entry point that ties the patterns together (a Facade).
 *
 *  - accounts are created by the AccountFactory and owned by the bank,
 *  - money operations are wrapped in Commands and run through one
 *    CommandHistory, so they can be undone/redone in order,
 *  - observers registered on the bank are attached to every account,
 *    existing and future.
 *
 * Freezing, unfreezing and closing are administrative actions, not money
 * transactions, so they are not undoable.
 */
class Bank {
 public:
  /**
   * @brief Creates a bank without accounts.
   * @param factory The factory used to create new accounts.
   */
  explicit Bank(AccountFactory factory = AccountFactory{});

  /**
   * @brief Opens a new account with the next free id ("ACC-0001", "ACC-0002", ...).
   * @param type The kind of account.
   * @param owner Name of the account holder.
   * @return The new account; it stays valid as long as the bank exists.
   * @throws BankError if @p owner is empty.
   */
  Account& openAccount(AccountType type, const std::string& owner);

  /**
   * @brief Looks up an account.
   * @param id The account id.
   * @return The account.
   * @throws AccountNotFound if there is no account with this id.
   */
  Account& account(const std::string& id);

  /**
   * @brief Looks up an account (read-only).
   * @param id The account id.
   * @return The account.
   * @throws AccountNotFound if there is no account with this id.
   */
  const Account& account(const std::string& id) const;

  /**
   * @brief The ids of all accounts.
   * @return The ids in ascending order.
   */
  std::vector<std::string> accountIds() const;

  /**
   * @brief The sum of all balances.
   * @return The total.
   */
  Money totalBalance() const;

  /**
   * @brief Deposits money (undoable).
   * @param id The account id.
   * @param amount The amount.
   * @throws AccountNotFound if the account does not exist.
   * @throws BankError (or a subclass) if the deposit is not possible.
   */
  void deposit(const std::string& id, Money amount);

  /**
   * @brief Withdraws money (undoable).
   * @param id The account id.
   * @param amount The amount.
   * @throws AccountNotFound if the account does not exist.
   * @throws BankError (or a subclass) if the withdrawal is not possible.
   */
  void withdraw(const std::string& id, Money amount);

  /**
   * @brief Moves money between two accounts, all or nothing (undoable).
   * @param from The id of the source account.
   * @param to The id of the target account.
   * @param amount The amount.
   * @throws AccountNotFound if either account does not exist.
   * @throws BankError (or a subclass) if the transfer is not possible.
   */
  void transfer(const std::string& from, const std::string& to, Money amount);

  /**
   * @brief Pays one month of interest into a savings account (undoable).
   * @param id The account id.
   * @return The interest paid.
   * @throws AccountNotFound if the account does not exist.
   * @throws InvalidOperation if the account is not a savings account.
   * @throws InvalidAmount if there is no interest to pay.
   */
  Money payInterest(const std::string& id);

  /**
   * @brief Freezes an account (not undoable).
   * @param id The account id.
   * @throws AccountNotFound if the account does not exist.
   * @throws InvalidOperation unless the account is active.
   */
  void freeze(const std::string& id) { account(id).freeze(); }

  /**
   * @brief Unfreezes an account (not undoable).
   * @param id The account id.
   * @throws AccountNotFound if the account does not exist.
   * @throws InvalidOperation unless the account is frozen.
   */
  void unfreeze(const std::string& id) { account(id).unfreeze(); }

  /**
   * @brief Closes an account (not undoable).
   * @param id The account id.
   * @throws AccountNotFound if the account does not exist.
   * @throws InvalidOperation if the balance is not zero or it is already closed.
   */
  void close(const std::string& id) { account(id).close(); }

  /**
   * @brief Undoes the most recent transaction.
   * @return false if there was nothing to undo.
   * @throws BankError (or a subclass) if it cannot be undone right now.
   */
  bool undo() { return history_.undo(); }

  /**
   * @brief Executes the most recently undone transaction again.
   * @return false if there was nothing to redo.
   * @throws BankError (or a subclass) if it cannot be executed right now.
   */
  bool redo() { return history_.redo(); }

  /**
   * @brief The transaction history.
   * @return The command history (read-only).
   */
  const CommandHistory& history() const { return history_; }

  /**
   * @brief Attaches an observer to all current and future accounts.
   *
   * The bank keeps the observer alive for its own lifetime.
   * @param observer The observer; nullptr is ignored.
   */
  void addObserver(const std::shared_ptr<AccountObserver>& observer);

 private:
  AccountFactory factory_;
  std::map<std::string, std::unique_ptr<Account>> accounts_;
  CommandHistory history_;
  std::vector<std::shared_ptr<AccountObserver>> observers_;
  int nextNumber_ = 1;
};

}  // namespace bank
