#pragma once
/**
 * @file check.hpp
 * @brief The whole test "framework": one macro and one summary.
 *
 * A test is an ordinary program. It prints what failed and returns 0 if
 * nothing did and 1 otherwise.
 */

#include <iostream>

namespace pemic::test {

    /** @brief How many checks have failed so far in this program. */
    inline int& failures()
    {
        static int count = 0;
        return count;
    }

    /** @brief Records one check; only the first few failures are printed. */
    inline void check(bool ok, const char* expression, const char* file, int line)
    {
        if (ok)
            return;

        if (++failures() <= 20)
            std::cout << file << ':' << line << ": FAIL: " << expression << '\n';
    }

    /** @brief Prints the verdict and gives main() its return value. */
    inline int report(const char* name)
    {
        if (failures() == 0)
        {
            std::cout << name << ": all checks passed\n";
            return 0;
        }

        std::cout << name << ": " << failures() << " check(s) failed\n";
        return 1;
    }

} // namespace pemic::test

#define CHECK(condition) ::pemic::test::check((condition), #condition, __FILE__, __LINE__)
