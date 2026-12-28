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
} // namespace

void test_errors()
{
    test_sign_flag();
    test_ldx_keeps_15_bits();
    test_jump_messages();
}
