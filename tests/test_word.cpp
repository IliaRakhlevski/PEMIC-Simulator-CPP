/**
 * @file test_word.cpp
 * @brief Checks the 24-bit word and the table of commands.
 *
 * The opcodes are written here once more, as they are printed in the book, so
 * that a slip in the program is not repeated by the test.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/InstructionTable.h"
#include "../Assembler Program/ProgramRunning.h"

#include <set>
#include <string>

namespace {

    struct BookEntry
    {
        const char* name;
        int opcode;
        const char* direct;    ///< Text of the command with address 99.
        const char* indexed;   ///< The same with IX = 1.
    };

    const BookEntry book[] = {
        { "ADD",  0x00, "ADD 0 99",  "ADD 1 99" },
        { "AND",  0x01, "AND 0 99",  "AND 1 99" },
        { "CMP",  0x02, "CMP 0 99",  "CMP 1 99" },
        { "HLT",  0x03, "HLT",       "HLT" },
        { "IN",   0x04, "IN 99",     "IN 99" },
        { "IRET", 0x05, "IRET",      "IRET" },
        { "JE",   0x06, "JE 99",     "JE 99" },
        { "JG",   0x07, "JG 99",     "JG 99" },
        { "JL",   0x08, "JL 99",     "JL 99" },
        { "JMP",  0x09, "JMP 99",    "JMP 99" },
        { "LDA",  0x0A, "LDA 0 99",  "LDA 1 99" },
        { "LDX",  0x0B, "LDX 0 99",  "LDX 1 99" },
        { "LDSW", 0x0C, "LDSW 0 99", "LDSW 1 99" },
        { "OR",   0x0D, "OR 0 99",   "OR 1 99" },
        { "OUT",  0x0E, "OUT 99",    "OUT 99" },
        { "SHL",  0x0F, "SHL",       "SHL" },
        { "STA",  0x10, "STA 0 99",  "STA 1 99" },
        { "STSW", 0x11, "STSW 0 99", "STSW 1 99" },
        { "STX",  0x12, "STX 0 99",  "STX 1 99" },
        { "SUB",  0x13, "SUB 0 99",  "SUB 1 99" },
    };

    void test_commands()
    {
        std::set<int> known;

        for (const BookEntry& entry : book)
        {
            known.insert(entry.opcode);

            const Instruction* instruction = InstructionTable::findByName(entry.name);
            CHECK(instruction != nullptr);
            if (instruction == nullptr)
                continue;

            CHECK(instruction->opcode == static_cast<Opcode>(entry.opcode));
            CHECK(InstructionTable::findByOpcode(static_cast<Opcode>(entry.opcode)) == instruction);

            for (bool indexed : { false, true })
                for (int address : { 0, 1, 99, 256, Word::MAX_ADDRESS })
                {
                    const Word word = Word::fromCommand(instruction->opcode, indexed, address);
                    CHECK(word.getKind() == WordKind::COMMAND);
                    CHECK(word.getOpcode() == static_cast<Opcode>(entry.opcode));
                    CHECK(word.isIndexed() == indexed);
                    CHECK(word.getAddress() == address);
                }

            CHECK(InstructionTable::getText(Word::fromCommand(instruction->opcode, false, 99)) == entry.direct);
            CHECK(InstructionTable::getText(Word::fromCommand(instruction->opcode, true, 99)) == entry.indexed);
        }

        for (int opcode = -1; opcode <= 0x100; opcode++)
            CHECK((InstructionTable::findByOpcode(static_cast<Opcode>(opcode)) != nullptr) == (known.count(opcode) == 1));

        for (const char* name : { "", "LNA", "lda", "LDA ", "UNK" })
            CHECK(InstructionTable::findByName(name) == nullptr);
    }

    void test_bits()
    {
        const Word command = Word::fromCommand(Opcode::LDA, false, 99);
        CHECK(command.getBits() == 0x0A0063);
        CHECK(command.getBitsText() == "000010100000000001100011");
        CHECK(Word::fromCommand(Opcode::SUB, true, Word::MAX_ADDRESS).getBits() == 0x13FFFF);

        // the same bits, but not the same word: the mark differs
        const Word number = Word::fromNumber(command.getNumber());
        CHECK(command.getNumber() == 655459);
        CHECK(number.getBits() == command.getBits());
        CHECK(number != command);
        CHECK(InstructionTable::getText(number) == "655459");
    }

    void test_numbers()
    {
        for (int number : { 0, 1, -1, 5, -5, 32767, 32768, Word::MAX_NUMBER, Word::MIN_NUMBER })
        {
            const Word word = Word::fromNumber(number);
            CHECK(word.getKind() == WordKind::DATA);
            CHECK(word.getNumber() == number);
            CHECK(InstructionTable::getText(word) == std::to_string(number));
        }

        CHECK(Word::MAX_NUMBER == 8388607);
        CHECK(Word::MIN_NUMBER == -8388608);
        CHECK(Word::fromNumber(-1).getBitsText() == std::string(24, '1'));
        CHECK(Word::fromNumber(Word::MIN_NUMBER).getBitsText() == "1" + std::string(23, '0'));
        CHECK(Word::fromNumber(Word::MAX_NUMBER + 1).getNumber() == Word::MIN_NUMBER);
    }

    void test_empty()
    {
        const Word empty;
        CHECK(empty.getKind() == WordKind::EMPTY);
        CHECK(InstructionTable::getText(empty) == "");

        // all three have the bits of zero, and ADD 0 0 is a real command
        CHECK(empty != Word::fromNumber(0));
        CHECK(empty != Word::fromCommand(Opcode::ADD, false, 0));
        CHECK(InstructionTable::getText(Word::fromCommand(Opcode::ADD, false, 0)) == "ADD 0 0");
    }

    /** @brief Every element shows its value as text and as bits, as many as it has. */
    void test_elements()
    {
        Computer computer;
        CHECK(computer.m_Memory.getCell(0).getValue().isEmpty());
        CHECK(computer.m_Memory.getCell(0).getValueText() == "");
        CHECK(computer.m_RegA.getValueText() == "0");

        ProgramRunning running(computer, Compiler::getCompiledProgram(
            "100\n5\n98 -1\n99 5\n100 LDA 98\n101 LDX 1 99\n102 CMP 99"));
        running.loadProgToMemory();

        // the same command is the same word, however it was written
        const Word command = computer.m_Memory.getCell(100).getValue();
        CHECK(command == Word::fromCommand(Opcode::LDA, false, 98));
        CHECK(computer.m_Memory.getCell(100).getValueText() == "LDA 0 98");
        CHECK(computer.m_Memory.getCell(100).getBitsText() == "000010100000000001100010");

        running.run();
        CHECK(computer.m_RegA.getValueText() == "-1");
        CHECK(computer.m_RegA.getBitsText() == std::string(24, '1'));
        CHECK(computer.m_RegIR.getValueText() == "CMP 0 99");
        CHECK(computer.m_RegIR.getBitsText() == "000000100000000001100011");
        CHECK(computer.m_RegX.getBitsText() == "000000000000101");
        CHECK(computer.m_RegPC.getBitsText() == "000000001100111");         // 103
        CHECK(computer.m_RegF.getBitsText() == "1");
        CHECK(computer.m_Port0.getBitsText() == "00000000");
        CHECK(computer.m_RegINT.getBitsText() == std::string(256, '0'));

        computer.resetAll();
        CHECK(computer.m_Memory.getCell(100).getValue().isEmpty());
    }

    /** @brief A number is not executed, even if its bits are those of a command. */
    void test_number_is_not_command()
    {
        Computer computer;
        ProgramRunning running(computer, Compiler::getCompiledProgram("100\n2\n99 5\n100 655459"));
        running.loadProgToMemory();
        running.run();

        CHECK(computer.m_Memory.getCell(100).getBitsText() == Word::fromCommand(Opcode::LDA, false, 99).getBitsText());
        CHECK(computer.m_RegA.getValueText() == "0");
        CHECK(computer.m_RegPC.getValueText() == "100");
    }

} // namespace

void test_word()
{
    test_commands();
    test_bits();
    test_numbers();
    test_empty();
    test_elements();
    test_number_is_not_command();
}
