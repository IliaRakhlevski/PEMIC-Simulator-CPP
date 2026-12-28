#pragma once
/**
 * @file tests.hpp
 * @brief The groups of tests that main() runs.
 */

#include <string>

/** @brief The 24-bit word and the table of commands. */
void test_word();

/** @brief Programs without a reference log. */
void test_running();

/** @brief The instructions one by one. */
void test_commands();

/** @brief The cycles tick by tick, pause and step. */
void test_ticks();

/** @brief Mistakes that were fixed and must not come back. */
void test_errors();

/** @brief Whole programs, compared with the C# version. */
void test_reference(const std::string& directory);
