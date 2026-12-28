/**
 * @file test_running.cpp
 * @brief Programs that have no reference log from the C# version.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <utility>

namespace {

    /** @brief A command may overwrite its own cell: the CPU executes the copy in IR. */
    void test_command_overwrites_itself()
    {
        CompiledProgram compiled = Compiler::getCompiledProgram("100\n3\n99 5\n100 LDA 99\n101 STA 101");
        CHECK(compiled.Errors.empty());

        ProgramRunning running(std::move(compiled));
        running.LoadProgToMemory();
        running.Run();

        Computer& computer = *Computer::instance();
        CHECK(computer.m_Memory.getCell(101).getValueText() == "5");
        CHECK(computer.m_RegPC.getValueText() == "102");
        CHECK(computer.m_RegIR.getValueText() == "STA 101");
    }

} // namespace

void test_running()
{
    test_command_overwrites_itself();
}
