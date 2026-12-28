/**
 * @file test_word.cpp
 * @brief Checks the 24-bit word and the table of commands.
 *
 * The opcodes are written here once more, as they are printed in the book, so
 * that a slip in the program is not repeated by the test.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Assembler Program/InstructionTable.h"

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

            CHECK(static_cast<int>(instruction->opcode) == entry.opcode);
            CHECK(InstructionTable::findByOpcode(entry.opcode) == instruction);

            for (bool indexed : { false, true })
                for (int address : { 0, 1, 99, 256, Word::MAX_ADDRESS })
                {
                    const Word word = Word::fromCommand(instruction->opcode, indexed, address);
                    CHECK(word.getKind() == WordKind::COMMAND);
                    CHECK(word.getOpcode() == entry.opcode);
                    CHECK(word.isIndexed() == indexed);
                    CHECK(word.getAddress() == address);
                }

            CHECK(InstructionTable::getText(Word::fromCommand(instruction->opcode, false, 99)) == entry.direct);
            CHECK(InstructionTable::getText(Word::fromCommand(instruction->opcode, true, 99)) == entry.indexed);
        }

        for (int opcode = -1; opcode <= 0x100; opcode++)
            CHECK((InstructionTable::findByOpcode(opcode) != nullptr) == (known.count(opcode) == 1));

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

} // namespace

void test_word()
{
    test_commands();
    test_bits();
    test_numbers();
    test_empty();
}
