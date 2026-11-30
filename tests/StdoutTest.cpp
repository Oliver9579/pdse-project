/**
 * @file StdoutTest.cpp
 * @brief Standard output tests: the text actually printed to std::cout is
 *        compared with the expected text.
 *
 * GoogleTest's CaptureStdout() redirects std::cout into a buffer until
 * GetCapturedStdout() returns everything that was printed in between.
 */
#include <gtest/gtest.h>

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "bank/Account.hpp"
#include "bank/AccountObserver.hpp"
#include "bank/Demo.hpp"
#include "bank/Errors.hpp"

using namespace bank;
using testing::internal::CaptureStdout;
using testing::internal::GetCapturedStdout;

namespace {

/// Reads a whole text file from tests/expected.
std::string readExpected(const std::string& name) {
  std::ifstream in(std::string(BANK_EXPECTED_OUTPUT_DIR) + "/" + name);
  EXPECT_TRUE(in.good()) << "missing expected output file " << name;
  std::stringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

}  // namespace

TEST(StandardOutput, TransactionLoggerPrintsOneLinePerEvent) {
  CheckingAccount acc("ACC-1", "Alice", euros(100));
  // the account only holds a weak reference, so the test keeps the observer alive
  auto logger = std::make_shared<TransactionLogger>(std::cout);
  acc.addObserver(logger);

  CaptureStdout();
  acc.deposit(euros(100));
  acc.withdraw(euros(25, 50));
  acc.freeze();
  const std::string output = GetCapturedStdout();

  EXPECT_EQ(output,
            "[ACC-1] deposit 100.00 -> balance 100.00\n"
            "[ACC-1] withdrawal 25.50 -> balance 74.50\n"
            "[ACC-1] state change active -> frozen\n");
}

TEST(StandardOutput, LowBalanceAlertPrintsOnlyBelowThreshold) {
  CheckingAccount acc("ACC-1", "Alice", euros(100));
  auto alert = std::make_shared<LowBalanceAlert>(euros(50), std::cout);
  acc.addObserver(alert);

  CaptureStdout();
  acc.deposit(euros(60));   // deposits never alert
  acc.withdraw(euros(5));   // 55.00: above the threshold, no output
  acc.withdraw(euros(10));  // 45.00: alert
  const std::string output = GetCapturedStdout();

  EXPECT_EQ(output, "ALERT [ACC-1] balance 45.00 is below 50.00\n");
}

TEST(StandardOutput, FailedOperationPrintsNothing) {
  SavingsAccount acc("ACC-1", "Alice", 1.0);
  auto logger = std::make_shared<TransactionLogger>(std::cout);
  acc.addObserver(logger);

  CaptureStdout();
  EXPECT_THROW(acc.withdraw(euros(1)), InsufficientFunds);
  const std::string output = GetCapturedStdout();

  EXPECT_EQ(output, "");
}

TEST(StandardOutput, StatementIsPrintedAsTable) {
  CheckingAccount acc("ACC-1", "Alice", euros(0));
  auto recorder = std::make_shared<StatementRecorder>();
  acc.addObserver(recorder);
  acc.deposit(euros(10));
  acc.withdraw(euros(3));
  acc.freeze();

  CaptureStdout();
  recorder->printStatement(std::cout, "ACC-1");
  const std::string output = GetCapturedStdout();

  EXPECT_EQ(output,
            "Statement of ACC-1\n"
            "event               amount     balance\n"
            "deposit             +10.00       10.00\n"
            "withdrawal           -3.00        7.00\n"
            "state change                      7.00  (active -> frozen)\n");
}

TEST(StandardOutput, DemoOutputMatchesExpectedFile) {
  CaptureStdout();
  runDemo(std::cout);
  const std::string output = GetCapturedStdout();

  EXPECT_EQ(output, readExpected("bank_demo_output.txt"));
}
