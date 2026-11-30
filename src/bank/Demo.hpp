/**
 * @file Demo.hpp
 * @brief The scripted walk-through of all design patterns used by bank_demo.
 */
#pragma once

#include <ostream>

namespace bank {

/**
 * @brief Runs the demo scenario and writes everything it does to @p out.
 *
 * Opens accounts (Factory), runs transactions with logging and a low balance
 * alert (Command + Observer), undoes and redoes them, pays interest, freezes
 * an account (State), shows how errors are reported and prints a statement.
 *
 * The output is fully deterministic, so it can be compared with an expected
 * output in the tests. The bank_demo program calls `runDemo(std::cout)`.
 * @param out Where to write the output, e.g. std::cout.
 */
void runDemo(std::ostream& out);

}  // namespace bank
