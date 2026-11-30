/**
 * @file main.cpp
 * @brief bank_demo: runs the scripted walk-through of all design patterns.
 *
 * The scenario itself lives in the library (bank::runDemo) so that its
 * standard output can be tested against the expected output.
 */

#include <iostream>

#include "bank/Demo.hpp"

/**
 * @brief Entry point of bank_demo.
 * @return 0 on success.
 */
int main() {
  bank::runDemo(std::cout);
  return 0;
}
