/**
 * @file main.cpp
 * @brief Runs all the tests. The argument is the directory with the reference files.
 */

#include "check.hpp"
#include "tests.hpp"

int main(int argc, char* argv[])
{
    test_word();
    test_running();
    test_commands();
    test_ticks();
    test_queue();
    test_simulator();
    test_history();
    test_errors();
    test_reference(argc > 1 ? argv[1] : "reference");

    return pemic::test::report("pemic_tests");
}
