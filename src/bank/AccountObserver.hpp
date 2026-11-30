/**
 * @file AccountObserver.hpp
 * @brief Notifications about account activity (Observer pattern).
 */
#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "bank/Money.hpp"

namespace bank {

/** @brief What kind of thing happened to an account. */
enum class EventType {
  Deposit,      ///< Money was paid in
  Withdrawal,   ///< Money was taken out
  StateChanged  ///< The account was frozen, unfrozen or closed
};

/**
 * @brief Converts an event type to text.
 * @param type The event type.
 * @return "deposit", "withdrawal" or "state change".
 */
std::string toString(EventType type);

/** @brief Something that happened to an account, sent to the observers. */
struct AccountEvent {
  EventType type;         ///< What happened
  std::string accountId;  ///< The account it happened to
  Money amount;           ///< The amount involved, zero for state changes
  Money balanceAfter;     ///< The balance after the event
  std::string detail;     ///< Extra text for state changes, e.g. "active -> frozen"
};

/**
 * @brief Design pattern: **Observer**. Interface of everything that reacts to account events.
 *
 * An Account (the *subject*) notifies all registered observers after every
 * successful deposit, withdrawal or state change. The account does not know
 * what the observers do (logging, alerting, keeping a statement), so new
 * reactions can be added without touching Account (loose coupling,
 * Open-Closed Principle).
 */
class AccountObserver {
 public:
  /** @brief Default constructor. */
  AccountObserver() = default;
  /** @brief Virtual destructor: observers are used through base class pointers. */
  virtual ~AccountObserver() = default;

  /** @name Not copyable or movable
   *  @brief Observers are shared through std::shared_ptr, never copied.
   */
  ///@{
  AccountObserver(const AccountObserver&) = delete;
  AccountObserver& operator=(const AccountObserver&) = delete;
  AccountObserver(AccountObserver&&) = delete;
  AccountObserver& operator=(AccountObserver&&) = delete;
  ///@}

  /**
   * @brief Called by the account after every successful operation.
   * @param event What happened.
   */
  virtual void onEvent(const AccountEvent& event) = 0;
};

/**
 * @brief Writes one line per event to a stream.
 *
 * Example output:
 * @code
 * [ACC-0001] deposit 100.00 -> balance 100.00
 * [ACC-0001] state change active -> frozen
 * @endcode
 */
class TransactionLogger final : public AccountObserver {
 public:
  /**
   * @brief Creates a logger.
   * @param out Where to write, e.g. std::cout; must outlive the logger.
   */
  explicit TransactionLogger(std::ostream& out) : out_(out) {}

  /**
   * @brief Writes the event as one line.
   * @param event What happened.
   */
  void onEvent(const AccountEvent& event) override;

 private:
  std::ostream& out_;
};

/** @brief Warns when a withdrawal leaves the balance below a threshold. */
class LowBalanceAlert final : public AccountObserver {
 public:
  /**
   * @brief Creates an alert.
   * @param threshold Balances below this value trigger an alert.
   * @param out Where to write the alerts; must outlive the alert.
   */
  LowBalanceAlert(Money threshold, std::ostream& out) : threshold_(threshold), out_(out) {}

  /**
   * @brief Writes an "ALERT" line if a withdrawal left the balance below the threshold.
   * @param event What happened; deposits and state changes never alert.
   */
  void onEvent(const AccountEvent& event) override;

  /**
   * @brief Number of alerts raised so far.
   * @return The alert count.
   */
  std::size_t alertCount() const { return alerts_; }

 private:
  Money threshold_;
  std::ostream& out_;
  std::size_t alerts_ = 0;
};

/** @brief Keeps every event in memory and can print a bank statement. */
class StatementRecorder final : public AccountObserver {
 public:
  /**
   * @brief Stores the event.
   * @param event What happened.
   */
  void onEvent(const AccountEvent& event) override { events_.push_back(event); }

  /**
   * @brief All events received so far, of all accounts, in order.
   * @return The recorded events.
   */
  const std::vector<AccountEvent>& events() const { return events_; }

  /**
   * @brief Prints the events of one account as a table.
   * @param out Where to print, e.g. std::cout.
   * @param accountId The account whose events are printed.
   */
  void printStatement(std::ostream& out, const std::string& accountId) const;

 private:
  std::vector<AccountEvent> events_;
};

}  // namespace bank
