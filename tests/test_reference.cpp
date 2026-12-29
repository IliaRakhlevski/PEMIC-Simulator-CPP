/**
 * @file test_reference.cpp
 * @brief Runs programs and compares the results with the C# simulator (2009).
 *
 * For every program the reference directory holds three files:
 *   name.asm    the program;
 *   name.log    the report written by the C# simulator, unchanged;
 *   name.state  its registers, flags and all used memory cells after the run;
 *   name.events values of the ports and interrupts set before the run, if any.
 *
 * The two simulators word some messages differently. normalize() lists every
 * difference that is accepted; anything else fails the test.
 */

#include "check.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/InstructionTable.h"
#include "../Assembler Program/ProgramRunning.h"
#include "../Computer Logic Elements/Computer.h"
#include "../Observer/ISimulatorObserver.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

    std::string value_of(const Word& value)
    {
        return value.isCommand() ? "command" : InstructionTable::getText(value);
    }

    /** @brief Writes down everything the simulator reports. */
    class Recorder : public ISimulatorObserver
    {
    public:
        std::vector<std::string> steps;
        std::map<std::string, std::string> values;   ///< Last reported value by element name.
        std::vector<std::string> transfers;          ///< "source + source -> destination".

        void onStep(const std::string& text) override
        {
            CHECK(pending_.empty());                 // the announced transfer has happened
            running_ = true;
            steps.push_back(text);
        }

        void onTransfer(const std::vector<const ComputerLogicElement*>& from, const ComputerLogicElement& to) override
        {
            CHECK(pending_.empty());
            pending_ = to.getElementName();

            std::string line;
            for (const ComputerLogicElement* element : from)
                line += (line.empty() ? "" : " + ") + element->getElementName();
            transfers.push_back(line + " -> " + pending_);

            // "Copy ..." messages show the value of their only source
            // ("first ... bits": the source has more bits than are copied)
            if (steps.back().find(" Copy ") != std::string::npos && steps.back().find("(first ") == std::string::npos)
                CHECK(from.size() == 1 && steps.back().find(from[0]->getValueText()) != std::string::npos);
        }

        void onElementChanged(const ComputerLogicElement& element) override
        {
            values[element.getElementName()] = element.getValueText();
            CHECK(!running_ || pending_ == element.getElementName());   // no change without a transfer
            pending_.clear();
        }

    private:
        std::string pending_;     ///< Destination of a transfer that has not happened yet.
        bool running_ = false;    ///< Loading a program changes memory without transfers.
    };

    /** @brief Implements only what it must. */
    class StepCounter : public ISimulatorObserver
    {
    public:
        std::size_t steps = 0;
        void onStep(const std::string&) override { ++steps; }
    };

    /** @brief Catches std::cout for as long as the object lives. */
    class CapturedOutput
    {
        std::ostringstream text_;
        std::streambuf* old_;

    public:
        CapturedOutput() : old_(std::cout.rdbuf(text_.rdbuf())) {}
        ~CapturedOutput() { release(); }

        CapturedOutput(const CapturedOutput&) = delete;
        CapturedOutput& operator=(const CapturedOutput&) = delete;

        /** @brief Gives std::cout back. */
        void release() { std::cout.rdbuf(old_); }

        std::string text() const { return text_.str(); }
    };

    void replace(std::string& text, const std::string& from, const std::string& to)
    {
        const std::size_t at = text.find(from);
        if (at != std::string::npos)
            text.replace(at, from.size(), to);
    }

    std::vector<std::string> split_lines(const std::string& text)
    {
        std::vector<std::string> lines;
        std::istringstream in(text);
        for (std::string line; std::getline(in, line);)
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            lines.push_back(line);
        }
        return lines;
    }

    bool read_file(const std::string& path, std::string& text)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in)
            return false;
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        return true;
    }

    /** @brief Brings one message to the wording shared by both simulators. */
    std::string normalize(std::string line)
    {
        // C#: "Set value  1 in register 'F'"
        replace(line, "Set value  ", "Set value ");

        // C# writes Z here, but the condition compares O with S
        replace(line, "O is equal to Z", "O is equal to S");
        replace(line, "O is not equal to Z", "O is not equal to S");

        // C#: "'ALU A' in A", C++: "'ALU A' in ALU"
        if (line.size() > 5 && line.compare(line.size() - 5, 5, " in A") == 0)
            line += "LU";

        // C#: "Performing of ADD command", C++: "Performing of 'ADD 0 99' command"
        const std::size_t quote = line.find("Performing of '");
        if (quote != std::string::npos)
        {
            const std::size_t name = quote + std::string("Performing of '").size();
            const std::size_t name_end = line.find_first_of(" '", name);
            line = line.substr(0, name - 1) + line.substr(name, name_end - name) + " command";
        }

        // C# shows the old value of MBR here and not the value of the port
        const std::size_t port = line.find(" (first 8 bits) from port ");
        if (port != std::string::npos)
            line.erase(0, port);

        // the results of jump conditions are indented differently
        const std::size_t first = line.find_first_not_of(' ');
        if (first != std::string::npos && line.find("erform jump") != std::string::npos)
            line.erase(0, first);

        while (!line.empty() && line.back() == ' ')
            line.pop_back();

        return line;
    }

    /** @brief True for the messages an ALU command writes in a different order. */
    bool is_alu_result(const std::string& line)
    {
        for (const char* flag : { "'S'", "'C'", "'Z'", "'O'" })
            if (line.find(std::string("in register ") + flag) != std::string::npos)
                return true;
        return line.find("from register 'ALU RES' to register 'A'") != std::string::npos;
    }

    std::vector<std::string> normalize(std::vector<std::string> lines)
    {
        for (std::string& line : lines)
            line = normalize(line);

        // C# sets the flags after the result is copied to A, C++ before it
        for (auto it = lines.begin(); it != lines.end();)
        {
            it = std::find_if(it, lines.end(), is_alu_result);
            const auto end = std::find_if_not(it, lines.end(), is_alu_result);
            std::sort(it, end);
            it = end;
        }
        return lines;
    }

    /** @brief Registers, flags and all memory cells, by name or by address. */
    std::map<std::string, std::string> machine_state(Computer& computer)
    {
        std::map<std::string, std::string> state{
            { "A", value_of(computer.m_RegA.getValue()) },
            { "X", value_of(computer.m_RegX.getValue()) },
            { "PC", value_of(computer.m_RegPC.getValue()) },
            { "MAR", value_of(computer.m_RegMAR.getValue()) },
            { "ICODE", value_of(computer.m_RegICODE.getValue()) },
            { "E", value_of(computer.m_RegE.getValue()) },
            { "F", value_of(computer.m_RegF.getValue()) },
            { "M", value_of(computer.m_RegM.getValue()) },
            { "S", value_of(computer.m_RegS.getValue()) },
            { "C", value_of(computer.m_RegC.getValue()) },
            { "Z", value_of(computer.m_RegZ.getValue()) },
            { "O", value_of(computer.m_RegO.getValue()) },
            { "SW", value_of(computer.m_RegSW.getValue()) },
            { "Port0", value_of(computer.m_Port0.getValue()) },
            { "Port1", value_of(computer.m_Port1.getValue()) },
            { "Port2", value_of(computer.m_Port2.getValue()) },
            { "Port3", value_of(computer.m_Port3.getValue()) },
        };

        for (int address = 0; address < MEMORY_SIZE; ++address)
            state[std::to_string(address)] = value_of(computer.m_Memory.getCell(address).getValue());

        return state;
    }

    void compare_logs(const std::vector<std::string>& expected, const std::vector<std::string>& actual)
    {
        CHECK(expected.size() == actual.size());

        const std::size_t count = std::min(expected.size(), actual.size());
        for (std::size_t i = 0; i < count; ++i)
        {
            const bool same_message = expected[i] == actual[i];
            CHECK(same_message);
            if (!same_message)
            {
                // after the first difference the rest of the log says little
                std::cout << "  message " << i + 1 << "\n    C#:  " << expected[i]
                          << "\n    C++: " << actual[i] << '\n';
                return;
            }
        }
    }

    void compare_states(const std::string& reference, std::map<std::string, std::string> actual)
    {
        for (const std::string& line : split_lines(reference))
        {
            std::istringstream in(line);
            std::string name, expected;
            in >> name >> expected;

            // C# clears ICODE when no interrupt waits, C++ keeps the last number
            if (name == "ICODE")
            {
                actual.erase(name);
                continue;
            }

            const bool same_value = actual[name] == expected;
            CHECK(same_value);
            if (!same_value)
                std::cout << "  " << name << ": C# " << expected << ", C++ " << actual[name] << '\n';
            actual.erase(name);
        }

        // the reference lists everything that was used, so the rest is untouched
        for (const auto& cell : actual)
        {
            const bool is_register = cell.first == "SW" || cell.first.compare(0, 4, "Port") == 0;
            const bool untouched = cell.second == (is_register ? "0" : "");
            CHECK(untouched);
            if (!untouched)
                std::cout << "  " << cell.first << ": empty in C#, C++ " << cell.second << '\n';
        }
    }

    /** @brief What the observer was told must agree with the machine itself. */
    void compare_reported_values(const Recorder& recorder, const std::map<std::string, std::string>& state)
    {
        const std::string cell = "MemoryCell_";
        for (const auto& reported : recorder.values)
        {
            const std::string& name = reported.first;
            std::string key;
            if (name.compare(0, cell.size(), cell) == 0)
                key = name.substr(cell.size());
            else if (name.compare(0, 9, "Register ") == 0)
                key = name.substr(9);
            else if (name.compare(0, 5, "Flag ") == 0)
                key = name.substr(5);

            const auto actual = state.find(key);
            if (actual != state.end() && actual->second != "command")
                CHECK(actual->second == reported.second);
        }

        CHECK(recorder.values.count("Register A") == 1);
        CHECK(recorder.values.count("MemoryCell_100") == 1);
    }

    /** @brief Looks for a run of transfers, for example those of one instruction. */
    bool contains(const std::vector<std::string>& all, const std::vector<std::string>& part)
    {
        return std::search(all.begin(), all.end(), part.begin(), part.end()) != all.end();
    }

    /** @brief Where the values of whole instructions come from and go to. */
    void check_transfers(const std::string& name, const std::vector<std::string>& transfers)
    {
        const std::string address = "Memory Bus Add", data = "Memory Bus Data", rw = " -> Memory Bus RW";

        if (name == "addition")
        {
            CHECK(contains(transfers, {                                    // fetch of 102 ADD 99
                "Register PC -> Register MAR", "Register MAR -> " + address, rw,
                "MemoryCell_102 -> " + data, data + " -> Register MBR", " -> Register PC",
                "Register MBR -> Register IR", " -> Flag E", " -> Flag F",
                "Register IR -> Register MAR", "Register MAR -> " + address, rw,      // execution
                "MemoryCell_99 -> " + data, data + " -> Register MBR",
                "Register MBR -> ALU Register MBR", "Register A -> ALU Register A",
                "ALU Register A + ALU Register MBR -> ALU Register Result",
                "ALU Register Result -> Flag S", "ALU Register Result -> Flag C",
                "ALU Register Result -> Flag Z", "ALU Register Result -> Flag O",
                "ALU Register Result -> Register A", " -> Flag E", " -> Flag F" }));
            CHECK(contains(transfers, {                                    // 103 STA 100
                "Register IR -> Register MAR", "Register A -> Register MBR", "Register MAR -> " + address, rw,
                "Register MBR -> " + data, data + " -> MemoryCell_100" }));
        }
        else if (name == "indexed_addressing")
        {
            CHECK(contains(transfers, { data + " -> Register MBR", "Register MBR -> Register X" }));
            CHECK(contains(transfers, {                                    // 101 LDA 1 0, X = 110
                "Register X + Register IR -> Register MAR", "Register MAR -> " + address, rw,
                "MemoryCell_110 -> " + data, data + " -> Register MBR", "Register MBR -> Register A" }));
        }
        else if (name == "shift_loop")
        {
            CHECK(contains(transfers, { "Register A -> ALU Register A", "ALU Register A -> ALU Register Result" }));
            CHECK(contains(transfers, { "Register IR -> Register PC" }));  // JL 101
        }
        else if (name == "status_word")
        {
            const std::string flags = "Flag S + Flag C + Flag O + Flag Z + Flag M";
            CHECK(contains(transfers, { flags + " -> Register SW", "Register SW -> Register MBR" }));
            CHECK(contains(transfers, { "Register MBR -> Register SW", "Register SW -> Flag S", "Register SW -> Flag C",
                "Register SW -> Flag O", "Register SW -> Flag Z", "Register SW -> Flag M" }));
        }
        else if (name == "ports")
        {
            CHECK(contains(transfers, {                                    // IN 0
                "Register IR -> Register MAR", "Register MAR -> IO Bus Add", " -> IO Bus RW",
                "Port 0 -> IO Bus Data", "IO Bus Data -> Register MBR", "Register MBR -> Register A" }));
            CHECK(contains(transfers, {                                    // OUT 3
                "Register IR -> Register MAR", "Register A -> Register MBR", "Register MAR -> IO Bus Add", " -> IO Bus RW",
                "Register MBR -> IO Bus Data", "IO Bus Data -> Port 3" }));
        }
        else if (name == "interrupts")
        {
            CHECK(contains(transfers, {                                    // IRET
                " -> Register MAR", " -> Flag M", "Register MAR -> " + address, rw,
                "MemoryCell_256 -> " + data, data + " -> Register MBR", "Register MBR -> Register PC" }));
        }
    }

    /** @brief Sets ports ("port 0 100") and raises interrupts ("interrupt 2"). */
    void apply_events(Computer& computer, const std::string& events)
    {
        for (const std::string& line : split_lines(events))
        {
            std::istringstream in(line);
            std::string kind;
            int number = 0, value = 0;
            in >> kind >> number;
            if (kind == "port" && in >> value)
                computer.getPort(number).setValue(Word::fromNumber(value));
            else if (kind == "interrupt")
                computer.m_RegINT.setValue(number, true);
            else
                CHECK(!"a known event");
        }
    }

    /** @param executed Receives the names of the instructions the program has executed. */
    void test_program(const std::string& directory, const std::string& name, std::set<std::string>& executed)
    {
        std::cout << name << '\n';

        std::string program, log, state, events;
        read_file(directory + "/" + name + ".events", events);     // optional
        const bool files_found = read_file(directory + "/" + name + ".asm", program)
            && read_file(directory + "/" + name + ".log", log)
            && read_file(directory + "/" + name + ".state", state);
        CHECK(files_found);
        if (!files_found)
            return;

        CompiledProgram compiled = Compiler::getCompiledProgram(program);
        CHECK(compiled.errors.empty());

        Computer computer;
        Recorder recorder;
        StepCounter counter;
        CapturedOutput console;
        {
            ProgramRunning running(computer, std::move(compiled));
            running.addObserver(recorder);
            running.addObserver(counter);
            running.loadProgToMemory();
            apply_events(computer, events);
            running.run();
        }
        const std::string printed = console.text();
        console.release();

        CHECK(printed.empty());                              // the core itself is silent
        std::cout << printed;                                // failed checks of the recorder
        CHECK(counter.steps == recorder.steps.size());       // every observer hears everything

        compare_logs(normalize(split_lines(log)), normalize(recorder.steps));

        const std::map<std::string, std::string> actual = machine_state(computer);
        compare_states(state, actual);
        compare_reported_values(recorder, actual);
        check_transfers(name, recorder.transfers);

        const std::string execute = "    Execute ";
        for (const std::string& step : recorder.steps)
            if (step.compare(0, execute.size(), execute) == 0)
                executed.insert(step.substr(execute.size(), step.find(' ', execute.size()) - execute.size()));

        // the observers were removed together with the program
        computer.getNotifier().step("nobody listens");
        CHECK(counter.steps == recorder.steps.size() && recorder.steps.back() != "nobody listens");
    }

} // namespace

void test_reference(const std::string& directory)
{
    std::set<std::string> executed;
    for (const char* name : { "addition", "indexed_addressing", "shift_loop", "equality_loop", "array",
                              "logic", "status_word", "ports", "interrupts" })
        test_program(directory, name, executed);

    // together the programs use every instruction of PEMIC
    CHECK(executed.size() == 20);
    for (const std::string& name : executed)
        CHECK(InstructionTable::findByName(name) != nullptr);
}
