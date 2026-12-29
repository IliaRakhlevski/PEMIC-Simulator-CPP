/**
 * @file test_errors.cpp
 * @brief Mistakes that were found in the core and must not come back.
 */

#include "check.hpp"
#include "run.hpp"
#include "tests.hpp"

#include "../ALU Operations/DataOperation.h"
#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <string>
#include <vector>

namespace {

    /** @brief S is bit 23, the sign of the result, and not bit 22. */
    void test_sign_flag()
    {
        const int min = Word::MIN_NUMBER, max = Word::MAX_NUMBER, bit22 = 4194304;

        DataOperation op_and(bit22, bit22);
        op_and.operationAND();
        CHECK(op_and.S == 0);

        DataOperation op_or(0, min);
        op_or.operationOR();
        CHECK(op_or.S == 1);

        DataOperation shift(0, bit22 / 2);
        shift.operationSHL();
        CHECK(shift.S == 0);

        DataOperation add(1, max);      // the sum does not fit and becomes negative
        add.operationADD();
        CHECK(add.S == 1 && add.O == 1);

        DataOperation subtract(0, bit22);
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
        CHECK(compiled.errors.size() <= 1);
        return compiled.errors.empty() ? "" : compiled.errors[0].text;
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

    /** @brief Every error knows its line in the text, empty lines and comments are counted. */
    void test_error_lines()
    {
        const auto lines_of = [](const std::string& program)
        {
            std::vector<int> lines;
            for (const CompileError& error : Compiler::getCompiledProgram(program).errors)
                lines.push_back(error.line);
            return lines;
        };
        using Lines = std::vector<int>;

        CHECK((lines_of("; start\n100\n\n; count\n3\n\n99 1\n100 LDA 0 v99\n; end\n101 LDQ 5") == Lines{ 8, 10 }));
        CHECK((lines_of("; start\r\n100\r\n\r\n1\r\n100 LDQ 5\r\n") == Lines{ 5 }));   // a file of Windows
        CHECK((lines_of("100\r1\r100 LDQ 5") == Lines{ 3 }));
        CHECK((lines_of("\nstart\n1\n100 HLT") == Lines{ 2 }));
        CHECK((lines_of("\n100\n\ncount\n100 HLT") == Lines{ 4 }));
        CHECK((lines_of("100\n\n7\n100 HLT") == Lines{ 3 }));                            // the number of lines is wrong
        CHECK((lines_of("100\n1") == Lines{ 0 }));                                        // no line is to blame
        CHECK((lines_of("") == Lines{ 0 }));
        CHECK(lines_of("100\n1\n100 HLT\n").empty());
    }

    /** @brief One cell is compiled by the same rules, without its address. */
    void test_compiled_cell()
    {
        CHECK(Compiler::getCompiledCell(" LDA  1 99 ").content == Word::fromCommand(Opcode::LDA, true, 99));
        CHECK(Compiler::getCompiledCell("-5").content == Word::fromNumber(-5));
        CHECK(Compiler::getCompiledCell("  ").content.isEmpty() && Compiler::getCompiledCell("").error.empty());
        CHECK(Compiler::getCompiledCell("LDQ 5").error == "First operand must be command");
        CHECK(!Compiler::getCompiledCell("8388608").error.empty());
    }

    /** @brief How many operands each of the 20 commands accepts, as in the C# version. */
    void test_operand_formats()
    {
        const auto check = [](const std::string& command, bool alone, bool address, bool mode)
        {
            const bool ok = error_of("100 " + command).empty() == alone
                && error_of("100 " + command + " 99").empty() == address
                && error_of("100 " + command + " 1 99").empty() == mode;
            CHECK(ok);
            if (!ok)
                std::cout << "  " << command << '\n';
        };

        for (const char* command : { "HLT", "IRET", "SHL" })
            check(command, true, false, false);
        for (const char* command : { "IN", "JE", "JG", "JL", "JMP", "OUT" })
            check(command, false, true, false);
        for (const char* command : { "ADD", "AND", "CMP", "LDA", "LDSW", "LDX", "OR", "STA", "STSW", "STX", "SUB" })
            check(command, false, true, true);
    }

    /** @brief Both reasons are named when JG or JL is not performed because of both. */
    void test_jump_reasons()
    {
        Run equal("100\n4\n99 5\n100 LDA 99\n101 CMP 99\n102 JG 110");
        CHECK(equal.reported("        Z = 1: NOT perform jump"));

        Run less("100\n4\n99 5\n100 LDA 99\n101 CMP 99\n102 JL 110");
        CHECK(less.reported("        O is equal to S, Z = 1: NOT perform jump"));

        Run jump("100\n5\n98 1\n99 5\n100 LDA 98\n101 CMP 99\n102 JL 110");
        CHECK(jump.reported("        O is not equal S and Z = 0: Perform jump to address 110"));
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
            const bool ok = compiled.errors.size() == 1 && compiled.errors[0].text == "Error: " + reason;
            CHECK(ok);
            if (!ok)
                std::cout << "  " << program << " -> "
                          << (compiled.errors.empty() ? "no errors" : compiled.errors[0].text) << '\n';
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
    /** @brief Wrong indexes are ignored, clearing works, the lowest interrupt is found. */
    void test_interrupt_register()
    {
        Computer computer;
        ComputerLogicINTReg& reg = computer.m_RegINT;
        CHECK(reg.isAllElementsFalse());

        reg.setValue(255, true);
        reg.setValue(7, true);
        CHECK(!reg.isAllElementsFalse());
        CHECK(reg.getMinOneBit() == 7);
        CHECK(reg.getValue(255));

        reg.clearValue();
        CHECK(reg.isAllElementsFalse());
        CHECK(reg.getMinOneBit() == -1);

        reg.setValue(-1, true);
        reg.setValue(256, true);
        CHECK(reg.isAllElementsFalse());
        CHECK(!reg.getValue(-1) && !reg.getValue(256));
    }

    /** @brief The address of the next command is saved in 256, the handler starts at the address in cell 5. */
    void test_interrupt_starts()
    {
        Run run("100\n5\n5 200\n99 7\n100 SHL\n101 SHL\n200 LDA 99", 5);

        CHECK(run.reported("Perform an interrupt"));
        CHECK(run.computer.m_Memory.getCell(256).getValueText() == "101");
        CHECK(run.computer.m_RegICODE.getValueText() == "5");
        CHECK(run.computer.m_RegM.getValueText() == "1");
        CHECK(run.computer.m_RegINT.isAllElementsFalse());
        CHECK(run.computer.m_RegA.getValueText() == "7");
        CHECK(run.computer.m_RegPC.getValueText() == "201");

        Run quiet("100\n1\n100 SHL");
        CHECK(!quiet.reported("Perform an interrupt"));

        Run wrong_handler("100\n2\n5 -1\n100 SHL", 5);
        CHECK(wrong_handler.reported("ERROR: Address -1 is outside the memory"));
    }

    /** @brief IRET is recognized after the program has been loaded into memory. */
    void test_iret_message()
    {
        Run run("100\n2\n256 101\n100 IRET");
        CHECK(run.reported("End of interrupt"));

        Run other("100\n1\n100 SHL");
        CHECK(!other.reported("End of interrupt"));
    }

    /** @brief A new program starts with an empty IR. */
    void test_reset_clears_ir()
    {
        Run run("100\n1\n100 SHL");
        CHECK(run.computer.m_RegIR.getValueText() == "SHL");
        run.computer.resetAll();
        CHECK(run.computer.m_RegIR.getValueText() == "0");
    }

    /** @brief A command is not a number: the program stops. */
    void test_command_as_data()
    {
        Run run("100\n3\n99 7\n100 LDA 101\n101 STA 99");

        CHECK(run.reported("ERROR: This line is command line and contains no data"));
        CHECK(run.steps.back() == "End of running");
        CHECK(run.computer.m_RegA.getValueText() == "0");
        CHECK(run.computer.m_RegPC.getValueText() == "101");
        CHECK(run.computer.m_Memory.getCell(99).getValueText() == "7");
    }

    /** @brief An empty cell holds nothing, not 0: it cannot be read and ends the program, as in C#. */
    void test_empty_cell()
    {
        Run read("100\n2\n100 LDA 50\n101 SHL");
        CHECK(read.reported("ERROR: Empty assembly line"));
        CHECK(read.steps.back() == "End of running");
        CHECK(read.computer.m_RegPC.getValueText() == "101");

        Run zero("100\n2\n50 0\n100 LDA 50");
        CHECK(!zero.reported("ERROR"));
        CHECK(zero.reported("Current assembly line is NULL. End of program running"));

        Run written("100\n4\n99 7\n100 LDA 99\n101 STA 50\n102 ADD 50");     // STA fills the cell
        CHECK(!written.reported("ERROR"));
        CHECK(written.computer.m_RegA.getValueText() == "14");

        Run data("100\n2\n100 SHL\n101 5");
        CHECK(data.reported("Current assembly line is DATA line. End of program running"));

        Run no_handler("100\n1\n100 SHL", 5);
        CHECK(no_handler.reported("ERROR: Empty assembly line"));
    }

    /** @brief The memory ends at 32767: the program stops instead of the simulator. */
    void test_address_outside_memory()
    {
        Run index("100\n3\n99 32767\n100 LDX 99\n101 LDA 1 1");
        CHECK(index.reported("ERROR: Address 32768 is outside the memory"));
        CHECK(index.steps.back() == "End of running");

        Run last_cell("32767\n1\n32767 SHL");
        CHECK(last_cell.reported("ERROR: Address 32768 is outside the memory"));

        Run jump_back("32767\n2\n32767 JMP 50\n50 5");    // a jump from the last cell is correct
        CHECK(!jump_back.reported("ERROR"));
        CHECK(jump_back.computer.m_RegPC.getValueText() == "50");
    }
} // namespace

void test_errors()
{
    test_sign_flag();
    test_ldx_keeps_15_bits();
    test_jump_messages();
    test_compiler_errors();
    test_error_lines();
    test_compiled_cell();
    test_operand_formats();
    test_jump_reasons();
    test_number_range();
    test_program_header();
    test_interrupt_register();
    test_interrupt_starts();
    test_iret_message();
    test_reset_clears_ir();
    test_command_as_data();
    test_empty_cell();
    test_address_outside_memory();
}
