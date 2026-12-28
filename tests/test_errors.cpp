/**
 * @file test_errors.cpp
 * @brief Mistakes that were found in the core and must not come back.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../ALU Operations/DataOperation.h"
#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace {

    /** @brief A computer that has run one program, and what it reported. */
    class Run : private ISimulatorObserver
    {
    public:
        Computer computer;
        std::vector<std::string> steps;

        /** @param interrupt Interrupt raised before the start, or -1. */
        explicit Run(const char* text, int interrupt = -1)
        {
            CompiledProgram compiled = Compiler::getCompiledProgram(text);
            CHECK(compiled.Errors.empty());

            ProgramRunning running(computer, std::move(compiled));
            running.add_observer(*this);
            running.LoadProgToMemory();
            if (interrupt >= 0)
                computer.m_RegINT.setValue(interrupt, true);
            running.Run();
        }

        bool reported(const std::string& text) const
        {
            return std::any_of(steps.begin(), steps.end(),
                [&](const std::string& step) { return step.find(text) != std::string::npos; });
        }

    private:
        void on_step(const std::string& text) override { steps.push_back(text); }
    };

    /** @brief S is bit 23, the sign of the result, and not bit 22. */
    void test_sign_flag()
    {
        const int min = -8388608, max = 8388607, bit22 = 4194304;

        DataOperation op_and(bit22, bit22, min, max);
        op_and.operationAND();
        CHECK(op_and.S == 0);

        DataOperation op_or(0, min, min, max);
        op_or.operationOR();
        CHECK(op_or.S == 1);

        DataOperation shift(0, bit22 / 2, min, max);
        shift.operationSHL();
        CHECK(shift.S == 0);

        DataOperation add(1, max, min, max);      // the sum does not fit and becomes negative
        add.operationADD();
        CHECK(add.S == 1 && add.O == 1);

        DataOperation subtract(0, bit22, min, max);
        subtract.operationSUB();
        CHECK(subtract.S == 0);

        // 4194304 > 0 and -8388608 < 0, so both jumps are performed
        Run greater("100\n5\n98 0\n99 4194304\n100 LDA 99\n101 CMP 98\n102 JG 110");
        CHECK(greater.computer.m_RegPC.getValueText() == "110");

        Run less("100\n5\n98 0\n99 -8388608\n100 LDA 99\n101 CMP 98\n102 JL 110");
        CHECK(less.computer.m_RegPC.getValueText() == "110");
    }

    /** @brief X has 15 bits: 32773 is 32768 + 5. */
    void test_ldx_keeps_15_bits()
    {
        Run run("100\n2\n99 32773\n100 LDX 99");
        CHECK(run.computer.m_RegX.getValueText() == "5");
    }

    /** @brief The conditions of JG and JL compare O with S, not with Z. */
    void test_jump_messages()
    {
        Run greater("100\n5\n98 5\n99 1\n100 LDA 99\n101 CMP 98\n102 JG 110");
        CHECK(greater.reported("O is not equal to S: NOT perform jump"));

        Run less("100\n5\n98 1\n99 5\n100 LDA 99\n101 CMP 98\n102 JL 110");
        CHECK(less.reported("O is equal to S: NOT perform jump"));
    }
    /** @brief The error of a program whose only wrong line is the last one. */
    std::string error_of(const std::string& line)
    {
        const CompiledProgram compiled = Compiler::getCompiledProgram("100\n1\n" + line);
        CHECK(compiled.Errors.size() <= 1);
        CHECK(compiled.numErrors == static_cast<int>(compiled.Errors.size()));
        return compiled.Errors.empty() ? "" : compiled.Errors[0];
    }

    /** @brief Every wrong line is rejected with an explanation. */
    void test_compiler_errors()
    {
        const auto explained = [](const std::string& line, const std::string& reason)
        {
            const bool ok = error_of(line) == "Error, line '" + line + "': " + reason;
            CHECK(ok);
            if (!ok)
                std::cout << "  " << line << " -> " << error_of(line) << '\n';
        };

        explained("100 LNA 0 99", "First operand must be command");
        explained("100 LNA 99", "First operand must be command");
        explained("100 LNA", "Operand must be number or command that has no parameters");
        explained("100 LDA 0 99 7", "Wrong number of operands");
        explained("100 LDA 99 ; load it", "Wrong number of operands");
        explained("100", "Wrong number of operands");
        explained("100 LDA", "Command has parameters");
        explained("100 LDA 32768", "Second operand must be address");
        explained("100 LDA 2 99", "Second operand must be addressing mode 0 or 1");
        explained("100 LDA 0 -1", "Third operand must be address");
        explained("100 JMP 0 99", "Command has one parameter only");
        explained("100 HLT 5", "Command has no parameters");
        explained("32768 LDA 99", "Command location error");
        explained("4294967396 LDA 99", "Command location error");      // 2^32 + 100
        explained("100 LDA 4294967395", "Second operand must be address");

        CHECK(error_of("100 LDA 1 99").empty());
        CHECK(error_of("100 SHL").empty());
    }

    /** @brief A number must fit into 24 bits. */
    void test_number_range()
    {
        const std::string reason = "Data value must be in range -8388608 ... 8388607";

        CHECK(error_of("100 8388607").empty());
        CHECK(error_of("100 -8388608").empty());
        for (const char* line : { "100 8388608", "100 -8388609", "100 9000000", "100 99999999999999999999" })
            CHECK(error_of(line).find(reason) != std::string::npos);
    }

    /** @brief The first two lines and the number of lines are checked too. */
    void test_program_header()
    {
        const auto rejected = [](const char* program, const std::string& reason)
        {
            const CompiledProgram compiled = Compiler::getCompiledProgram(program);
            const bool ok = compiled.Errors.size() == 1 && compiled.Errors[0] == "Error: " + reason;
            CHECK(ok);
            if (!ok)
                std::cout << "  " << program << " -> "
                          << (compiled.Errors.empty() ? "no errors" : compiled.Errors[0]) << '\n';
        };

        const std::string start = "First line of program must be start address";
        rejected("LDA\n1\n100 SHL", start);
        rejected("32768\n1\n100 SHL", start);

        const std::string count = "Second line of program must be number of lines in program";
        rejected("100\nLDA\n100 SHL", count);
        rejected("100\n-1\n100 SHL", count);

        const std::string too_short = "Program must have at least 3 lines of code";
        rejected("", too_short);
        rejected("100\n0", too_short);
        rejected("100\n1\n\n   \n; 100 SHL", too_short);      // empty lines and comments do not count

        const std::string mismatch = "Number of lines doesn't match the second line parameter";
        rejected("100\n2\n100 SHL", mismatch);
        rejected("100\n1\n100 SHL\n101 SHL", mismatch);
    }
} // namespace

void test_errors()
{
    test_sign_flag();
    test_ldx_keeps_15_bits();
    test_jump_messages();
    test_compiler_errors();
    test_number_range();
    test_program_header();
}
