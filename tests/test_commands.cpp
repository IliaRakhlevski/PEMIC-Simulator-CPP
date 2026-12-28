/**
 * @file test_commands.cpp
 * @brief The instructions one by one, with the values where they are easy to get wrong.
 *
 * Whole programs with all 20 instructions are compared with the C# version in test_reference.cpp.
 */

#include "run.hpp"
#include "tests.hpp"

#include <string>

namespace {

    void set(ComputerLogicBuffer& element, int number) { element.setValue(Word::fromNumber(number)); }

    /** @brief The flags as "S C O Z M", in the order of the bits of SW. */
    std::string flags(const Computer& computer)
    {
        return computer.m_RegS.getValueText() + computer.m_RegC.getValueText() + computer.m_RegO.getValueText()
            + computer.m_RegZ.getValueText() + computer.m_RegM.getValueText();
    }

    void test_and()
    {
        Run run("100\n4\n98 12\n99 10\n100 LDA 98\n101 AND 99");
        CHECK(run.computer.m_RegA.getValueText() == "8");
        CHECK(flags(run.computer) == "00000");

        Run zero("100\n4\n98 12\n99 3\n100 LDA 98\n101 AND 99");
        CHECK(zero.computer.m_RegA.getValueText() == "0");
        CHECK(flags(zero.computer) == "00010");

        Run negative("100\n4\n98 -1\n99 -8\n100 LDA 98\n101 AND 99");
        CHECK(negative.computer.m_RegA.getValueText() == "-8");
        CHECK(flags(negative.computer) == "10000");
    }

    void test_or()
    {
        Run run("100\n4\n98 12\n99 10\n100 LDA 98\n101 OR 99");
        CHECK(run.computer.m_RegA.getValueText() == "14");
        CHECK(flags(run.computer) == "00000");

        Run negative("100\n4\n98 5\n99 -8388608\n100 LDA 98\n101 OR 99");
        CHECK(negative.computer.m_RegA.getValueText() == "-8388603");
        CHECK(flags(negative.computer) == "10000");

        Run zero("100\n3\n99 0\n100 LDA 99\n101 OR 99");
        CHECK(flags(zero.computer) == "00010");
    }

    /** @brief The cell gets X only, nothing of the command that was in MBR. */
    void test_stx()
    {
        Run run("100\n4\n99 32767\n100 LDX 99\n101 STX 50\n102 LDA 50");
        CHECK(run.cell(50) == "32767");
        CHECK(run.computer.m_RegA.getValueText() == "32767");
        CHECK(run.computer.m_RegX.getValueText() == "32767");

        Run indexed("100\n3\n99 5\n100 LDX 99\n101 STX 1 200");
        CHECK(indexed.cell(205) == "5");
        CHECK(indexed.cell(200) == "");
    }

    /** @brief Nothing is executed after HLT, and PC stays at the next command. */
    void test_hlt()
    {
        const auto interrupt = [](Computer& computer) { computer.m_RegINT.setValue(5, true); };
        Run run("100\n3\n99 7\n100 HLT\n101 LDA 99", interrupt);

        CHECK(run.reported("    Execute HLT command"));
        CHECK(run.steps[run.steps.size() - 2] == "HLT command: Stop counter");
        CHECK(run.steps.back() == "End of running");
        CHECK(run.computer.m_RegPC.getValueText() == "101");
        CHECK(run.computer.m_RegA.getValueText() == "0");
        CHECK(!run.reported("Perform an interrupt"));

        // the same program can be started again
        Computer computer;
        ProgramRunning again(computer, Compiler::getCompiledProgram("100\n3\n99 7\n100 LDA 99\n101 HLT"));
        for (int i = 0; i < 2; i++)
        {
            again.loadProgToMemory();
            CHECK(computer.m_RegA.getValueText() == "0");
            again.run();
            CHECK(computer.m_RegA.getValueText() == "7");
            CHECK(computer.m_RegPC.getValueText() == "102");      // HLT was reached again
        }
    }

    /** @brief The program goes on from the command before which it was interrupted. */
    void test_iret()
    {
        Run run("100\n8\n5 200\n98 1\n99 7\n100 SHL\n101 ADD 98\n102 HLT\n200 LDA 99\n201 IRET", 5);
        CHECK(run.reported("End of interrupt"));
        CHECK(run.computer.m_RegA.getValueText() == "8");      // 7 from the handler + 1
        CHECK(run.computer.m_RegPC.getValueText() == "103");
        CHECK(run.computer.m_RegM.getValueText() == "0");

        // PC receives 15 bits: 32773 is 32768 + 5
        Run bits("100\n2\n256 32773\n100 IRET");
        CHECK(bits.computer.m_RegPC.getValueText() == "5");

        Run nowhere("100\n1\n100 IRET");                       // nothing was saved
        CHECK(nowhere.reported("ERROR: Empty assembly line"));
    }

    /** @brief Every bit of SW sets its own flag, the other 19 bits are ignored. */
    void test_ldsw()
    {
        const char* const expected[] = { "10000", "01000", "00100", "00010", "00001" };
        for (int bit = 0; bit < 5; bit++)
        {
            const std::string number = std::to_string(1 << bit);
            Run run(("100\n2\n99 " + number + "\n100 LDSW 99").c_str());
            CHECK(flags(run.computer) == expected[bit]);
            CHECK(run.computer.m_RegSW.getValueText() == number);
        }

        Run high("100\n2\n99 -32\n100 LDSW 99", [](Computer& computer) { set(computer.m_RegZ, 1); });
        CHECK(flags(high.computer) == "00000");
        CHECK(high.computer.m_RegSW.getValueText() == "0");
    }

    /** @brief Every flag sets its own bit, and LDSW restores what STSW has saved. */
    void test_stsw()
    {
        ComputerLogicBuffer Computer::* const all[] =
            { &Computer::m_RegS, &Computer::m_RegC, &Computer::m_RegO, &Computer::m_RegZ, &Computer::m_RegM };
        for (int bit = 0; bit < 5; bit++)
        {
            Run run("100\n1\n100 STSW 50", [&](Computer& computer) { set(computer.*all[bit], 1); });
            CHECK(run.cell(50) == std::to_string(1 << bit));
            CHECK(run.computer.m_RegSW.getValueText() == std::to_string(1 << bit));
        }

        // 5 = 5 sets Z, 1 + 5 clears it, LDSW sets it again, so the jump is performed
        Run restored("100\n8\n98 1\n99 5\n100 LDA 99\n101 CMP 99\n102 STSW 50\n103 ADD 98\n104 LDSW 50\n105 JE 110");
        CHECK(restored.computer.m_RegPC.getValueText() == "110");
    }

    /** @brief IN reads the port with its number and replaces the whole A. */
    void test_in()
    {
        const auto ports = [](Computer& computer)
        {
            for (int i = 0; i < PORT_COUNT; i++)
                set(computer.getPort(i), 200 + i);
        };

        for (int i = 0; i < PORT_COUNT; i++)       // the C# version reads port 2 instead of port 3
        {
            const std::string port = std::to_string(i);
            Run run(("100\n3\n99 -1\n100 LDA 99\n101 IN " + port).c_str(), ports);
            CHECK(run.computer.m_RegA.getValueText() == std::to_string(200 + i));
            CHECK(run.reported("Copy value " + std::to_string(200 + i) + " (first 8 bits) from port " + port));
        }

        Run wrong("100\n1\n100 IN 4");
        CHECK(wrong.reported("ERROR: There is no port 4 (0 - 3)"));
        CHECK(wrong.steps.back() == "End of running");
    }

    /** @brief OUT writes the low 8 bits of A to one port and leaves A unchanged. */
    void test_out()
    {
        for (int i = 0; i < PORT_COUNT; i++)
        {
            Run run(("100\n3\n99 1000\n100 LDA 99\n101 OUT " + std::to_string(i)).c_str());
            for (int port = 0; port < PORT_COUNT; port++)
                CHECK(run.computer.getPort(port).getValueText() == (port == i ? "232" : "0"));
            CHECK(run.computer.m_RegA.getValueText() == "1000");
        }

        Run negative("100\n3\n99 -1\n100 LDA 99\n101 OUT 0");
        CHECK(negative.computer.m_Port0.getValueText() == "255");
        CHECK(negative.computer.m_Port0.getBitsText() == "11111111");

        Run wrong("100\n1\n100 OUT 32767");
        CHECK(wrong.reported("ERROR: There is no port 32767 (0 - 3)"));
    }

} // namespace

void test_commands()
{
    test_and();
    test_or();
    test_stx();
    test_hlt();
    test_iret();
    test_ldsw();
    test_stsw();
    test_in();
    test_out();
}
