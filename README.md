# BankSystem: design patterns in C++

A small bank account system written in C++17 for the *Production Software
Engineering* design patterns assignment. You can open checking and savings
accounts, deposit, withdraw, transfer, pay interest, freeze and close
accounts, and **undo/redo** transactions. Each feature is built around a
classic Gang of Four design pattern.

| Requirement               | Where                                                       |
|---------------------------|-------------------------------------------------------------|
| C++ source code           | `src/bank/` (library), `app/main.cpp` (demo program)        |
| Design patterns           | State, Command, Observer, Factory (see *Design patterns* below) |
| Doxygen documentation     | every header in `src/bank/`; `cmake --build build --target docs` |
| Git commit history        | one commit per feature (`git log --reverse`)                |
| CMake                     | `CMakeLists.txt`, `src/`, `app/`, `tests/`, `cmake/`        |
| GoogleTest tests          | `tests/`: 51 GoogleTest tests + 1 CTest output test, ~98% line coverage |
| Standard output tests     | `tests/StdoutTest.cpp`, `bank_demo.stdout` (see *Standard output tests* below) |
| Exception tests           | `EXPECT_THROW` in every test file, no manual try/catch      |
| Continuous integration    | `.github/workflows/ci.yml` (build, tests, docs)             |

## Build and run

Requirements: a C++17 compiler (GCC, Clang or Apple Clang), CMake 3.16+ and
Git. GoogleTest is downloaded automatically if it is not installed.

```bash
cmake -S . -B build                          # configure (out-of-source)
cmake --build build                          # compile
ctest --test-dir build --output-on-failure   # run all tests
./build/app/bank_demo                        # run the demo scenario
cmake --build build --target docs            # Doxygen docs -> build/docs/html/index.html
```

`./build.sh [Debug|Release] [--docs]` does all of the above in one step.

On macOS: `xcode-select --install` (compiler), `brew install cmake doxygen`.

Optional test coverage report (needs `lcov`, e.g. `brew install lcov`):

```bash
cmake -S . -B build-cov -DBANK_ENABLE_COVERAGE=ON
cmake --build build-cov --target coverage    # report in build-cov/coverage/index.html
```

## Project structure

```
CMakeLists.txt            top-level build: options, C++17, subdirectories
build.sh                  configure + build + test + demo in one step
cmake/                    compiler warnings, coverage and Doxygen helpers
src/bank/                 the bank_core library
  Money                   exact money amounts (integer cents)
  Errors                  exception hierarchy (BankError, InsufficientFunds, ...)
  Account                 Account, CheckingAccount, SavingsAccount
  AccountFactory          Factory pattern
  AccountState            State pattern (Active, Frozen, Closed)
  AccountObserver         Observer pattern (logger, alert, statement)
  Command                 Command pattern (transactions, undo/redo history)
  Bank                    ties everything together
  Demo                    the demo scenario (runDemo), used by bank_demo
app/main.cpp              bank_demo: calls runDemo(std::cout)
tests/                    GoogleTest tests, one file per component
  expected/               expected standard output of bank_demo
  CompareOutput.cmake     runs a program and compares its output (CTest)
.github/workflows/ci.yml  CI: build + tests on Linux and macOS, Doxygen docs
```

## Design patterns

```mermaid
classDiagram
    class Account {
        <<abstract>>
        +deposit(Money)
        +withdraw(Money)
        +freeze() / unfreeze() / close()
        +availableFunds()* Money
        -state : AccountState*
        -observers : weak_ptr~AccountObserver~[]
    }
    Account <|-- CheckingAccount
    Account <|-- SavingsAccount
    AccountFactory ..> Account : creates

    class AccountState { <<interface>> }
    AccountState <|-- ActiveState
    AccountState <|-- FrozenState
    AccountState <|-- ClosedState
    Account --> AccountState : current state

    class AccountObserver { <<interface>> +onEvent(AccountEvent) }
    AccountObserver <|-- TransactionLogger
    AccountObserver <|-- LowBalanceAlert
    AccountObserver <|-- StatementRecorder
    Account --> AccountObserver : notifies

    class Command { <<interface>> +execute() +undo() }
    Command <|-- DepositCommand
    Command <|-- WithdrawCommand
    Command <|-- TransferCommand
    Command <|-- InterestCommand
    CommandHistory o-- Command : undo/redo stacks
    Command --> Account

    Bank --> AccountFactory
    Bank *-- Account
    Bank --> CommandHistory
```

### State: what an account may do (`AccountState.hpp`)
*Problem:* a frozen account must not allow withdrawals, a closed one must not
allow anything. With a status flag every method becomes
`if (frozen) … else if (closed) …`.
*Solution:* each state is a class (`ActiveState`, `FrozenState`, `ClosedState`)
and `Account` forwards every operation to its current state object. The base
class rejects everything, so each state only overrides what it allows. The
states hold no data, so one shared instance of each serves all accounts.

| operation | Active      | Frozen      | Closed |
|-----------|-------------|-------------|--------|
| deposit   | yes         | yes         | no     |
| withdraw  | yes         | no          | no     |
| freeze    | → Frozen    | no          | no     |
| unfreeze  | no          | → Active    | no     |
| close     | → Closed\*  | → Closed\*  | no     |

\* only with a zero balance

### Command: transactions with undo/redo (`Command.hpp`)
*Problem:* a plain `account.withdraw(x)` call cannot be undone, stored or
listed.
*Solution:* every transaction is an object with `execute()` and `undo()`.
`CommandHistory` (the *invoker*) keeps undo and redo stacks. Undo is a
reversing operation through the normal account API, like a bank reversal
entry, so the rules still apply: a deposit on a frozen account cannot be
undone until it is unfrozen. A transfer is all or nothing.

### Observer: reacting to account activity (`AccountObserver.hpp`)
*Problem:* logging, alerts and statements should not be hard-coded into
`Account`.
*Solution:* the account (the *subject*) sends an `AccountEvent` to all
registered observers after every successful operation. New reactions are new
observer classes, and `Account` does not change. Observers are stored as
`std::weak_ptr`, so the account never keeps them alive and never calls a
destroyed one.

### Factory: creating accounts (`AccountFactory.hpp`)
*Problem:* callers should not have to know the concrete account classes or
their default settings.
*Solution:* `AccountFactory::create(AccountType, id, owner)` returns a
`std::unique_ptr<Account>`. It is the only place that knows `CheckingAccount`,
`SavingsAccount`, the overdraft limit and the interest rate.

### Design principles applied
- **Program to an interface:** `Bank` works with `Account&`, `Command` and
  `AccountObserver`, not with concrete classes.
- **Open-Closed:** new states, commands or observers are new classes; existing
  code does not change.
- **Single responsibility:** money arithmetic (`Money`), rules per state,
  reactions per observer, and creation in the factory each live in their own
  class.
- **Encapsulate what varies:** the allowed operations (state), the reactions
  (observers) and the transactions (commands).
- **Favor composition over inheritance:** an account *has* a state and *has*
  observers.

### Other decisions
- **Money is stored as integer cents**, not `double`, so `0.10 + 0.20 == 0.30`
  exactly (there is a test for this).
- **Errors are exceptions** with specific types, so the caller and the tests
  can tell `InsufficientFunds` from `InvalidOperation`.
- Accounts are **non-copyable**: each one is a unique entity.

## Tests

`ctest --test-dir build` runs 52 tests: 51 GoogleTest tests and one CTest
test of the real program's output.

| File                   | Tests                                                   |
|------------------------|---------------------------------------------------------|
| `MoneyTest.cpp`        | exact arithmetic, formatting, parsing invalid input     |
| `AccountTest.cpp`      | deposits, withdrawals, overdraft, interest, factory     |
| `AccountStateTest.cpp` | every state transition, allowed and rejected operations |
| `ObserverTest.cpp`     | notifications, weak references, logger, alert, statement |
| `CommandTest.cpp`      | undo/redo, rollback of failed transfers, history rules  |
| `BankTest.cpp`         | the whole flow across several accounts                  |
| `StdoutTest.cpp`       | printed output of observers, statement and the demo     |

### Standard output tests
The text the program prints is compared with the expected text, character
by character:

- `StdoutTest.cpp` captures `std::cout` with GoogleTest's
  `testing::internal::CaptureStdout()` / `GetCapturedStdout()` and compares
  it with `EXPECT_EQ`, e.g.:
  ```cpp
  CaptureStdout();
  acc.deposit(euros(100));
  EXPECT_EQ(GetCapturedStdout(), "[ACC-1] deposit 100.00 -> balance 100.00\n");
  ```
  The whole demo scenario is compared with `tests/expected/bank_demo_output.txt`.
- The CTest test `bank_demo.stdout` runs the real `bank_demo` executable and
  compares its standard output with the same file. On a mismatch the actual
  output is written to `build/tests/bank_demo_actual_output.txt`, so
  `diff` shows exactly what changed.

### Exception tests
Errors are checked with GoogleTest's assertions, never with a manual
try/catch, e.g.:
```cpp
EXPECT_THROW(account.withdraw(euros(1000)), InsufficientFunds);
```
`EXPECT_THROW` fails both when nothing is thrown and when a different
exception type is thrown.

## Documentation

All public classes and functions are documented with Doxygen comments
(`@brief`, `@param`, `@return`, `@throws`). `cmake --build build --target docs`
generates the HTML documentation into `build/docs/html` (this README is the
main page). Undocumented members are reported as warnings; the CI builds the
docs with `-DBANK_DOCS_WARNINGS_AS_ERRORS=ON`, so it fails on any of them, and
attaches the HTML documentation to every run as a downloadable artifact.
