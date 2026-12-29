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

/** @brief The queue between threads. */
void test_queue();

/** @brief The computer in its own thread. */
void test_simulator();

/** @brief Steps back. */
void test_history();

/** @brief Why an element holds its value. */
void test_origin();

/** @brief Mistakes that were fixed and must not come back. */
void test_errors();

/** @brief The programs from the pages of Help. */
void test_help(const std::string& directory);

/** @brief Whole programs, compared with the C# version. */
void test_reference(const std::string& directory);
