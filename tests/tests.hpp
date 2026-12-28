#pragma once
/**
 * @file tests.hpp
 * @brief The groups of tests that main() runs.
 */

#include <string>

/** @brief The 24-bit word and the table of commands. */
void test_word();

/** @brief Whole programs, compared with the C# version. */
void test_reference(const std::string& directory);
