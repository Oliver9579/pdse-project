/**
 * @file Command.hpp
 * @brief Bank transactions as objects with undo/redo (Command pattern).
 */
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "bank/Account.hpp"
#include "bank/Money.hpp"

namespace bank {

/**
 * @brief Design pattern: **Command**. Interface of all transactions.
 *
 * Every transaction is an object that knows how to execute() itself and how
 * to undo() it. Because a transaction is an object, it can be stored in a
 * history, undone, redone, logged or queued, none of which is possible with
 * a plain `account.withdraw(x)` call.
 *
 * Undo is done with a *reversing* operation through the normal Account API
 * (undoing a deposit is a withdrawal), the way real banks post a reversal
 * instead of erasing history. So all rules still apply: e.g. undoing a
 * deposit on a frozen account is rejected.
 */
class Command {
 public:
  /** @brief Default constructor. */
  Command() = default;
  /** @brief Virtual destructor: commands are owned through std::unique_ptr<Command>. */
  virtual ~Command() = default;

  /** @name Not copyable or movable
   *  @brief A command refers to accounts and is owned by exactly one history.
   */
  ///@{
  Command(const Command&) = delete;
  Command& operator=(const Command&) = delete;
  Command(Command&&) = delete;
  Command& operator=(Command&&) = delete;
  ///@}

  /**
   * @brief Performs the transaction.
   * @throws BankError (or a subclass) if the transaction is not possible.
   */
  virtual void execute() = 0;

  /**
   * @brief Reverses a previously executed transaction.
   * @throws BankError (or a subclass) if the reversal is not possible right now.
   */
  virtual void undo() = 0;

  /**
   * @brief Human readable description of the transaction.
   * @return For example "deposit 100.00 to ACC-0001".
   */
  virtual std::string describe() const = 0;
};

/** @brief Pays money into an account; undo withdraws it again. */
class DepositCommand final : public Command {
 public:
  /**
   * @brief Creates the command (nothing happens until execute()).
   * @param account The account to deposit to; must outlive the command.
   * @param amount The amount to deposit.
   */
  DepositCommand(Account& account, Money amount) : account_(account), amount_(amount) {}

  /**
   * @brief Deposits the amount.
   * @throws InvalidAmount if the amount is not positive.
   * @throws InvalidOperation if the account is closed.
   */
  void execute() override { account_.deposit(amount_); }

  /**
   * @brief Withdraws the deposited amount again.
   * @throws InvalidOperation if the account is frozen or closed.
   * @throws InsufficientFunds if the money is no longer available.
   */
  void undo() override { account_.withdraw(amount_); }

  /**
   * @brief Description of the transaction.
   * @return "deposit <amount> to <account id>".
   */
  std::string describe() const override;

 private:
  Account& account_;
  Money amount_;
};

/** @brief Takes money out of an account; undo pays it back in. */
class WithdrawCommand final : public Command {
 public:
  /**
   * @brief Creates the command (nothing happens until execute()).
   * @param account The account to withdraw from; must outlive the command.
   * @param amount The amount to withdraw.
   */
  WithdrawCommand(Account& account, Money amount) : account_(account), amount_(amount) {}

  /**
   * @brief Withdraws the amount.
   * @throws InvalidAmount if the amount is not positive.
   * @throws InsufficientFunds if the account does not have enough funds.
   * @throws InvalidOperation if the account is frozen or closed.
   */
  void execute() override { account_.withdraw(amount_); }

  /**
   * @brief Deposits the withdrawn amount again.
   * @throws InvalidOperation if the account is closed.
   */
  void undo() override { account_.deposit(amount_); }

  /**
   * @brief Description of the transaction.
   * @return "withdraw <amount> from <account id>".
   */
  std::string describe() const override;

 private:
  Account& account_;
  Money amount_;
};

/**
 * @brief Moves money between two accounts, all or nothing.
 *
 * If the deposit to the target fails, the withdrawal from the source is
 * rolled back, so money is never lost or created.
 */
class TransferCommand final : public Command {
 public:
  /**
   * @brief Creates the command (nothing happens until execute()).
   * @param from The account to take the money from; must outlive the command.
   * @param to The account to pay the money to; must outlive the command.
   * @param amount The amount to transfer.
   * @throws InvalidOperation if @p from and @p to are the same account.
   */
  TransferCommand(Account& from, Account& to, Money amount);

  /**
   * @brief Withdraws from the source and deposits to the target.
   * @throws BankError (or a subclass) if either step fails; nothing changes then.
   */
  void execute() override;

  /**
   * @brief Moves the money back from the target to the source.
   * @throws BankError (or a subclass) if either step fails; nothing changes then.
   */
  void undo() override;

  /**
   * @brief Description of the transaction.
   * @return "transfer <amount> from <source id> to <target id>".
   */
  std::string describe() const override;

 private:
  Account& from_;
  Account& to_;
  Money amount_;
};

/**
 * @brief Pays one month of interest into a savings account.
 *
 * The amount is computed on the first execute() and remembered, so undo and
 * redo use the same amount even though the balance has changed meanwhile.
 */
class InterestCommand final : public Command {
 public:
  /**
   * @brief Creates the command (nothing happens until execute()).
   * @param account The savings account; must outlive the command.
   */
  explicit InterestCommand(SavingsAccount& account) : account_(account) {}

  /**
   * @brief Deposits the monthly interest.
   * @throws InvalidAmount if there is no interest to pay (zero balance).
   * @throws InvalidOperation if the account is closed.
   */
  void execute() override;

  /**
   * @brief Withdraws the paid interest again.
   * @throws InvalidOperation if the account is frozen or closed.
   */
  void undo() override;

  /**
   * @brief Description of the transaction.
   * @return "interest <amount> to <account id>".
   */
  std::string describe() const override;

  /**
   * @brief The interest paid.
   * @return The amount, zero before the first execute().
   */
  Money amount() const { return amount_; }

 private:
  SavingsAccount& account_;
  Money amount_;
  bool computed_ = false;
};

/**
 * @brief The *invoker* of the Command pattern: executes commands and keeps
 *        undo/redo stacks.
 */
class CommandHistory {
 public:
  /**
   * @brief Executes a command and records it.
   *
   * On success the command goes on the undo stack and the redo stack is
   * cleared. If the command throws, nothing is recorded.
   * @param command The command to execute; the history takes ownership.
   * @throws BankError if @p command is null, or whatever the command throws.
   */
  void execute(std::unique_ptr<Command> command);

  /**
   * @brief Undoes the most recent command.
   *
   * If the undo itself throws, the history is left unchanged, so it can be
   * tried again later.
   * @return false if there was nothing to undo, true otherwise.
   * @throws BankError (or a subclass) if the command cannot be undone right now.
   */
  bool undo();

  /**
   * @brief Executes the most recently undone command again.
   * @return false if there was nothing to redo, true otherwise.
   * @throws BankError (or a subclass) if the command cannot be executed right now.
   */
  bool redo();

  /**
   * @brief Checks whether there is anything to undo.
   * @return true if undo() would do something.
   */
  bool canUndo() const { return !undo_.empty(); }

  /**
   * @brief Checks whether there is anything to redo.
   * @return true if redo() would do something.
   */
  bool canRedo() const { return !redo_.empty(); }

  /**
   * @brief Descriptions of the undoable commands.
   * @return The descriptions, most recent first.
   */
  std::vector<std::string> undoList() const;

 private:
  std::vector<std::unique_ptr<Command>> undo_;
  std::vector<std::unique_ptr<Command>> redo_;
};

}  // namespace bank
