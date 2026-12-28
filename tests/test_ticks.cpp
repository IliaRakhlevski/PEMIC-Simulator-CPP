/**
 * @file test_ticks.cpp
 * @brief The machine tick by tick: every cycle, every instruction, pause and step.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace {

    using Prepare = std::function<void(Computer&)>;

    void set(ComputerLogicBuffer& element, int number) { element.setValue(Word::fromNumber(number)); }

    /** @brief A loaded program that waits for ticks. Remembers what receives a value. */
    class Machine : private ISimulatorObserver
    {
    public:
        Computer computer;
        ProgramRunning program;
        std::vector<std::string> steps;

        explicit Machine(const char* text, const Prepare& prepare = [](Computer&) {})
            : program(computer, Compiler::getCompiledProgram(text))
        {
            program.addObserver(*this);
            program.loadProgToMemory();
            prepare(computer);
        }

        /** @brief Performs one tick and gives the elements it has changed: "MAR, MBR". */
        std::string tick()
        {
            changed_.clear();
            program.tick();
            return changed_;
        }

        void ticks(int count)
        {
            while (count-- > 0)
                program.tick();
        }

        int time() const { return program.getControlUnit().getCounter(); }
        Cycle cycle() const { return program.getControlUnit().getCycle(); }
        std::uint64_t count() const { return program.getControlUnit().getTickCount(); }

    private:
        std::string changed_;

        void onStep(const std::string& text) override { steps.push_back(text); }

        void onTransfer(const std::vector<const ComputerLogicElement*>&, const ComputerLogicElement& to) override
        {
            std::string name = to.getElementName();
            for (const std::string word : { "Register ", "Flag " })
                if (name.find(word) != std::string::npos)
                    name.erase(name.find(word), word.size());
            changed_ += (changed_.empty() ? "" : ", ") + name;
        }
    };

    void check_tick(const std::string& what, const std::string& expected, const std::string& actual)
    {
        CHECK(expected == actual);
        if (expected != actual)
            std::cout << "  " << what << "\n    expected: " << expected << "\n    actual:   " << actual << '\n';
    }

    const char* const READ = "Memory Bus Add, Memory Bus RW, Memory Bus Data, MBR";

    /** @brief t0 MAR <- PC; t1 MBR <- Mem[MAR], PC <- PC + 1; t2 IR <- MBR; t3 F <- 0, E <- 1. */
    void test_fetch()
    {
        Machine machine("100\n2\n99 7\n100 LDA 99");
        Computer& computer = machine.computer;

        machine.tick();
        CHECK(computer.m_RegMAR.getValueText() == "100");
        CHECK(computer.m_RegPC.getValueText() == "100");
        CHECK(machine.time() == 1 && machine.cycle() == Cycle::FETCH);

        check_tick("fetch t1", std::string(READ) + ", PC", machine.tick());
        CHECK(computer.m_RegMBR.getValueText() == "LDA 0 99");
        CHECK(computer.m_RegPC.getValueText() == "101");
        CHECK(computer.m_RegIR.getValueText() == "0");

        check_tick("fetch t2", "IR", machine.tick());
        CHECK(computer.m_RegIR.getValueText() == "LDA 0 99");
        CHECK(machine.time() == 3 && machine.cycle() == Cycle::FETCH);

        check_tick("fetch t3", "E, F", machine.tick());
        CHECK(machine.time() == 0 && machine.cycle() == Cycle::EXECUTE);
        CHECK(machine.count() == 4);
    }

    /** @brief What every instruction does on t0 - t3, by the tables of the book. */
    void test_execute()
    {
        struct Case
        {
            const char* command;
            std::array<std::string, 4> ticks;
            Prepare prepare = [](Computer&) {};
        };

        const std::string read = READ;
        const std::string write = "Memory Bus Add, Memory Bus RW, Memory Bus Data, MemoryCell_99";
        const std::string flags = "S, C, Z, O";
        const std::string alu = "ALU MBR, ALU A, ALU Result, " + flags;
        const std::string end = "E, F";
        const auto equal = [](Computer& computer) { set(computer.m_RegZ, 1); };
        const auto less = [](Computer& computer) { set(computer.m_RegS, 1); };

        const std::vector<Case> cases = {
            { "ADD 99",  { "MAR", read, alu + ", A", end } },
            { "SUB 99",  { "MAR", read, alu + ", A", end } },
            { "AND 99",  { "MAR", read, alu + ", A", end } },
            { "OR 99",   { "MAR", read, alu + ", A", end } },
            { "CMP 99",  { "MAR", read, alu, end } },
            { "LDA 99",  { "MAR", read, "A", end } },
            { "LDX 99",  { "MAR", read, "X", end } },
            { "LDSW 99", { "MAR", read, "SW, S, C, O, Z, M", end } },
            { "STA 99",  { "MAR", "MBR", write, end } },
            { "STX 99",  { "MAR", "MBR", write, end } },
            { "STSW 99", { "MAR", "SW, MBR", write, end } },
            { "IN 2",    { "MAR", "IO Bus Add, IO Bus RW, IO Bus Data, MBR", "A", end } },
            { "OUT 2",   { "MAR", "MBR", "IO Bus Add, IO Bus RW, IO Bus Data, Port 2", end } },
            { "IRET",    { "MAR", "M, " + read, "PC", end },
                         [](Computer& computer) { computer.m_Memory.setCellValue(256, Word::fromNumber(50)); } },
            { "SHL",     { "ALU A, ALU Result, " + flags + ", A", "", "", end } },
            { "JMP 50",  { "PC", "", "", end } },
            { "JE 50",   { "PC", "", "", end }, equal },
            { "JG 50",   { "PC", "", "", end } },
            { "JL 50",   { "PC", "", "", end }, less },
            { "JE 50",   { "", "", "", end } },              // the condition is false
            { "JG 50",   { "", "", "", end }, less },
            { "JL 50",   { "", "", "", end } },
            { "HLT",     { "", "", "", "" } },
        };
        CHECK(cases.size() == 20 + 3);

        for (const Case& item : cases)
        {
            const std::string name = item.command;
            const std::string text = "100\n2\n99 7\n100 " + name;
            Machine machine(text.c_str(), item.prepare);
            machine.ticks(4);
            CHECK(machine.cycle() == Cycle::EXECUTE);

            if (name == "HLT")
            {
                check_tick(name, "", machine.tick());
                CHECK(machine.program.isStopped());
                CHECK(machine.time() == 0);          // CTR has stopped
                CHECK(machine.count() == 5);
                continue;
            }

            for (int time = 0; time < 4; ++time)
            {
                CHECK(machine.time() == time);
                check_tick(name + " t" + std::to_string(time), item.ticks[time], machine.tick());
            }
            CHECK(machine.time() == 0 && machine.cycle() == Cycle::FETCH);
            CHECK(machine.count() == 8);
        }
    }

    /** @brief The interrupt cycle comes after the command and takes four ticks. */
    void test_interrupt()
    {
        Machine machine("100\n4\n5 200\n100 SHL\n101 HLT\n200 IRET");
        Computer& computer = machine.computer;

        machine.ticks(6);
        computer.m_RegINT.setValue(5, true);         // in the middle of SHL
        machine.ticks(1);
        check_tick("SHL t3", "E", machine.tick());   // F stays 0
        CHECK(machine.cycle() == Cycle::INTERRUPT);

        check_tick("interrupt t0", "ICODE, MAR, MBR", machine.tick());
        CHECK(computer.m_RegMAR.getValueText() == "256");
        CHECK(computer.m_RegMBR.getValueText() == "101");

        check_tick("interrupt t1", "Memory Bus Add, Memory Bus RW, Memory Bus Data, MemoryCell_256, M, INT", machine.tick());
        CHECK(computer.m_Memory.getCell(256).getValueText() == "101");
        CHECK(computer.m_RegINT.isAllElementsFalse());

        check_tick("interrupt t2", std::string("MAR, ") + READ, machine.tick());
        CHECK(computer.m_RegPC.getValueText() == "101");

        check_tick("interrupt t3", "PC, F", machine.tick());
        CHECK(computer.m_RegPC.getValueText() == "200");
        CHECK(machine.cycle() == Cycle::FETCH && machine.count() == 12);

        machine.program.run();                       // IRET and HLT
        CHECK(computer.m_RegPC.getValueText() == "102");
        CHECK(machine.count() == 12 + 8 + 5);
    }

    const char* const ADDITION = "101\n5\n98 2000\n99 1000\n101 LDA 98\n102 ADD 99\n103 STA 100";

    /** @brief A program performed tick by tick reports the same as one that is run. */
    void test_ticks_equal_run()
    {
        Machine whole(ADDITION);
        whole.program.run();
        CHECK(whole.program.isStopped());
        CHECK(whole.count() == 3 * 8);

        Machine single(ADDITION);
        do
            single.program.tick();
        while (!single.program.isStopped());

        Machine steps(ADDITION);
        do
            steps.program.step();
        while (!steps.program.isStopped());

        CHECK(single.steps == whole.steps);
        CHECK(steps.steps == whole.steps);
        CHECK(single.count() == whole.count());
        CHECK(single.computer.m_Memory.getCell(100).getValueText() == "3000");
    }

    /** @brief What start, pause and tick do in each of the three states. */
    void test_states()
    {
        Machine machine(ADDITION);
        ProgramRunning& program = machine.program;
        CHECK(program.isStopped());

        program.pause();                             // nothing to pause
        CHECK(program.isStopped() && machine.steps.empty());

        program.start();
        CHECK(program.isRunning() && machine.count() == 0);

        machine.ticks(13);                           // the middle of ADD
        CHECK(program.isRunning());
        program.start();                             // it runs already
        CHECK(machine.count() == 13);

        program.pause();
        CHECK(program.isPaused());
        program.pause();
        CHECK(program.isPaused());

        program.tick();                              // a single tick, still paused
        CHECK(program.isPaused() && machine.count() == 14);

        program.start();                             // goes on and does not begin again
        CHECK(program.isRunning() && machine.count() == 14);

        program.run();
        CHECK(program.isStopped());
        CHECK(machine.count() == 24);
        CHECK(machine.computer.m_RegA.getValueText() == "3000");

        program.tick();                              // begins again, paused
        CHECK(program.isPaused() && machine.count() == 1);
        CHECK(machine.computer.m_RegPC.getValueText() == "101");

        program.loadProgToMemory();
        CHECK(program.isStopped());
    }

    /** @brief A step ends together with the command; the interrupt cycle is a step of its own. */
    void test_step()
    {
        Machine machine("100\n3\n5 200\n100 SHL\n200 IRET");
        ProgramRunning& program = machine.program;

        program.step();
        CHECK(program.isPaused());
        CHECK(machine.count() == 8 && machine.computer.m_RegPC.getValueText() == "101");

        program.loadProgToMemory();
        machine.ticks(6);
        machine.computer.m_RegINT.setValue(5, true);
        program.step();                              // the rest of SHL
        CHECK(machine.count() == 8 && machine.cycle() == Cycle::INTERRUPT);
        program.step();
        CHECK(machine.count() == 12 && machine.computer.m_RegPC.getValueText() == "200");
        program.step();                              // IRET
        CHECK(machine.count() == 20 && machine.computer.m_RegPC.getValueText() == "101");
        program.step();                              // cell 101 is empty
        CHECK(program.isStopped() && machine.count() == 20);
    }

    /** @brief Pauses the program from outside when ADD begins, as a button of a GUI would. */
    class Pauser : public ISimulatorObserver
    {
    public:
        ProgramRunning* program = nullptr;

        void onStep(const std::string& text) override
        {
            if (text.find("Execute ADD") != std::string::npos)
                program->pause();
        }
    };

    void test_pause_during_run()
    {
        Pauser pauser;
        Machine machine(ADDITION);
        pauser.program = &machine.program;
        machine.program.addObserver(pauser);

        machine.program.run();
        CHECK(machine.program.isPaused());
        CHECK(machine.count() == 8 + 5);             // the tick is finished, the command is not
        CHECK(machine.computer.m_RegA.getValueText() == "2000");

        machine.program.run();
        CHECK(machine.program.isStopped());
        CHECK(machine.computer.m_Memory.getCell(100).getValueText() == "3000");
    }

    /** @brief An error on any tick stops the program, and it can be started again. */
    void test_error_on_tick()
    {
        Machine machine("100\n1\n100 LDA 50");
        machine.program.start();
        machine.ticks(5);
        CHECK(machine.program.isRunning());
        machine.program.tick();                      // t1 reads an empty cell
        CHECK(machine.program.isStopped());
        CHECK(machine.steps.back() == "End of running");

        machine.computer.m_Memory.setCellValue(50, Word::fromNumber(7));
        machine.program.run();
        CHECK(machine.computer.m_RegA.getValueText() == "7");
        CHECK(machine.count() == 8);
    }

    /** @brief One clock gives ticks to two computers; the paused one waits. */
    void test_common_clock()
    {
        Machine first(ADDITION);
        Machine second("200\n4\n99 7\n100 4\n200 LDA 99\n201 SUB 100");
        const std::array<ProgramRunning*, 2> programs = { &first.program, &second.program };
        const auto clock = [&](int ticks)
        {
            while (ticks-- > 0)
                for (ProgramRunning* program : programs)
                    if (program->isRunning())
                        program->tick();
        };

        first.program.start();
        second.program.start();
        clock(5);
        second.program.pause();
        clock(100);
        CHECK(first.program.isStopped() && first.count() == 24);
        CHECK(second.program.isPaused() && second.count() == 5);

        second.program.start();
        clock(100);
        CHECK(second.program.isStopped() && second.count() == 16);
        CHECK(first.computer.m_RegA.getValueText() == "3000");
        CHECK(second.computer.m_RegA.getValueText() == "3");
    }

} // namespace

void test_ticks()
{
    test_fetch();
    test_execute();
    test_interrupt();
    test_ticks_equal_run();
    test_states();
    test_step();
    test_pause_during_run();
    test_error_on_tick();
    test_common_clock();
}
