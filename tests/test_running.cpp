/**
 * @file test_running.cpp
 * @brief Programs that have no reference log from the C# version.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <string>
#include <utility>

namespace {

    /** @brief Loads and runs a program without errors. */
    void run(Computer& computer, const char* text)
    {
        CompiledProgram compiled = Compiler::getCompiledProgram(text);
        CHECK(compiled.Errors.empty());

        ProgramRunning running(computer, std::move(compiled));
        running.LoadProgToMemory();
        running.Run();
    }

    /** @brief A command may overwrite its own cell: the CPU executes the copy in IR. */
    void test_command_overwrites_itself()
    {
        Computer computer;
        run(computer, "100\n3\n99 5\n100 LDA 99\n101 STA 101");

        CHECK(computer.m_Memory.getCell(101).getValueText() == "5");
        CHECK(computer.m_RegPC.getValueText() == "102");
        CHECK(computer.m_RegIR.getValueText() == "STA 101");
    }

    /** @brief Address 0 is an address like any other: a jump to it does not end the run. */
    void test_jump_to_zero()
    {
        Computer computer;
        run(computer, "100\n4\n99 5\n0 LDA 99\n1 SHL\n100 JMP 0");

        CHECK(computer.m_RegA.getValueText() == "10");
        CHECK(computer.m_RegPC.getValueText() == "2");
    }

    /** @brief Runs a program on another computer while its own one is in the middle of a command. */
    class Interloper : public ISimulatorObserver
    {
    public:
        Computer other;
        bool started = false;

        void on_step(const std::string& text) override
        {
            if (!started && text.find("Execute ADD command") != std::string::npos)
            {
                started = true;
                run(other, "200\n4\n99 7\n100 4\n200 LDA 99\n201 SUB 100");
            }
        }
    };

    /** @brief Two computers share nothing, even if their programs are interleaved. */
    void test_two_computers()
    {
        Interloper interloper;
        Computer computer;
        {
            CompiledProgram compiled = Compiler::getCompiledProgram(
                "101\n5\n98 2000\n99 1000\n101 LDA 98\n102 ADD 99\n103 STA 100");
            ProgramRunning running(computer, std::move(compiled));
            running.add_observer(interloper);
            running.LoadProgToMemory();
            running.Run();
        }

        CHECK(interloper.started);
        CHECK(computer.m_RegA.getValueText() == "3000");
        CHECK(computer.m_RegPC.getValueText() == "104");
        CHECK(computer.m_Memory.getCell(99).getValueText() == "1000");
        CHECK(computer.m_Memory.getCell(100).getValueText() == "3000");

        CHECK(interloper.other.m_RegA.getValueText() == "3");
        CHECK(interloper.other.m_RegPC.getValueText() == "202");
        CHECK(interloper.other.m_Memory.getCell(99).getValueText() == "7");
        CHECK(interloper.other.m_Memory.getCell(100).getValueText() == "4");
    }

} // namespace

void test_running()
{
    test_command_overwrites_itself();
    test_jump_to_zero();
    test_two_computers();
}
