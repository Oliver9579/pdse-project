#include "bank/Demo.hpp"

#include <memory>
#include <string>

#include "bank/Bank.hpp"
#include "bank/Errors.hpp"
#include "bank/Version.hpp"

namespace bank {

namespace {

void heading(std::ostream& out, const std::string& title) {
  out << "\n=== " << title << " ===\n";
}

void printBalances(std::ostream& out, const Bank& bank) {
  for (const auto& id : bank.accountIds()) {
    const auto& a = bank.account(id);
    out << "  " << id << "  " << a.owner() << " (" << toString(a.type()) << ", "
        << a.stateName() << "): " << a.balance().toString() << '\n';
  }
}

}  // namespace

void runDemo(std::ostream& out) {
  out << "BankSystem " << version() << " demo\n";

  Bank bank;  // accounts are created by the AccountFactory inside

  // Observer: three independent reactions to account events
  auto logger = std::make_shared<TransactionLogger>(out);
  auto alert = std::make_shared<LowBalanceAlert>(euros(100), out);
  auto statements = std::make_shared<StatementRecorder>();
  bank.addObserver(logger);
  bank.addObserver(alert);
  bank.addObserver(statements);

  heading(out, "Factory: open accounts");
  const auto alice = bank.openAccount(AccountType::Checking, "Alice").id();
  const auto bob = bank.openAccount(AccountType::Savings, "Bob").id();
  printBalances(out, bank);

  heading(out, "Command: transactions (observers log them)");
  bank.deposit(alice, euros(1000));
  bank.transfer(alice, bob, euros(250));
  bank.withdraw(alice, euros(900));  // uses the checking overdraft -> alert
  printBalances(out, bank);

  heading(out, "Command: undo / redo");
  out << "Undo list:";
  for (const auto& d : bank.history().undoList()) {
    out << " [" << d << "]";
  }
  out << '\n';
  bank.undo();  // the 900.00 withdrawal is reversed
  printBalances(out, bank);
  bank.redo();
  bank.undo();
  const Money interest = bank.payInterest(bob);
  out << "Interest paid to Bob: " << interest.toString() << '\n';

  heading(out, "State: freeze, try to withdraw, unfreeze");
  bank.freeze(alice);
  try {
    bank.withdraw(alice, euros(10));
  } catch (const InvalidOperation& e) {
    out << "Rejected: " << e.what() << '\n';
  }
  bank.deposit(alice, euros(5));  // deposits still arrive on a frozen account
  bank.unfreeze(alice);

  heading(out, "Errors are reported, not ignored");
  try {
    bank.withdraw(bob, euros(10000));
  } catch (const InsufficientFunds& e) {
    out << "Rejected: " << e.what() << '\n';
  }
  try {
    bank.close(bob);
  } catch (const InvalidOperation& e) {
    out << "Rejected: " << e.what() << '\n';
  }

  heading(out, "Final balances");
  printBalances(out, bank);
  out << "Total: " << bank.totalBalance().toString() << '\n';
  out << "Low balance alerts: " << alert->alertCount() << '\n';

  heading(out, "Observer: statement of " + alice);
  statements->printStatement(out, alice);
}

}  // namespace bank
