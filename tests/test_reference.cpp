/**
 * @file test_reference.cpp
 * @brief Runs programs and compares the results with the C# simulator (2009).
 *
 * For every program the reference directory holds three files:
 *   name.asm    the program;
 *   name.log    the report written by the C# simulator, unchanged;
 *   name.state  its registers, flags and all used memory cells after the run.
 *
 * The two simulators word some messages differently. normalize() lists every
 * difference that is accepted; anything else fails the test.
 */

#include "check.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"
#include "../Computer Logic Elements/Computer.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

    /** @brief Sends std::cout to a string for as long as the object lives. */
    class CapturedOutput
    {
        std::ostringstream text_;
        std::streambuf* old_;

    public:
        CapturedOutput() : old_(std::cout.rdbuf(text_.rdbuf())) {}
        ~CapturedOutput() { std::cout.rdbuf(old_); }

        CapturedOutput(const CapturedOutput&) = delete;
        CapturedOutput& operator=(const CapturedOutput&) = delete;

        std::string text() const { return text_.str(); }
    };

    bool starts_with(const std::string& text, const std::string& prefix)
    {
        return text.compare(0, prefix.size(), prefix) == 0;
    }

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

        // C# always shows the addressing mode: "LDA 0 98" is "LDA 98"
        if (line.find("Copy command '") != std::string::npos)
            replace(line, " 0 ", " ");

        // C#: "'ALU A' in A", C++: "'ALU A' in ALU"
        if (line.size() > 5 && line.compare(line.size() - 5, 5, " in A") == 0)
            line += "LU";

        // C#: "Performing of ADD command", C++: "Performing of 'ADD 99' command"
        const std::size_t quote = line.find("Performing of '");
        if (quote != std::string::npos)
        {
            const std::size_t name = quote + std::string("Performing of '").size();
            const std::size_t name_end = line.find_first_of(" '", name);
            line = line.substr(0, name - 1) + line.substr(name, name_end - name) + " command";
        }

        // an empty cell is null in C# and holds 0 in C++
        replace(line, "assembly line is NULL.", "assembly line is DATA line.");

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

    std::string value_of(Assembler* value)
    {
        const auto* data = dynamic_cast<const AssemblerData*>(value);
        return data != nullptr ? std::to_string(data->getNumber()) : "command";
    }

    /** @brief Registers, flags and all memory cells, by name or by address. */
    std::map<std::string, std::string> machine_state()
    {
        Computer& computer = *Computer::instance();

        std::map<std::string, std::string> state{
            { "A", value_of(computer.m_RegA->getValue(false)) },
            { "X", value_of(computer.m_RegX->getValue(false)) },
            { "PC", value_of(computer.m_RegPC->getValue(false)) },
            { "MAR", value_of(computer.m_RegMAR->getValue(false)) },
            { "ICODE", value_of(computer.m_RegICODE->getValue(false)) },
            { "E", value_of(computer.m_RegE->getValue(false)) },
            { "F", value_of(computer.m_RegF->getValue(false)) },
            { "M", value_of(computer.m_RegM->getValue(false)) },
            { "S", value_of(computer.m_RegS->getValue(false)) },
            { "C", value_of(computer.m_RegC->getValue(false)) },
            { "Z", value_of(computer.m_RegZ->getValue(false)) },
            { "O", value_of(computer.m_RegO->getValue(false)) },
        };

        for (std::size_t address = 0; address < MEMORY_SIZE; ++address)
            state[std::to_string(address)] = value_of(computer.m_Memory->getCellValue(address, false));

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

            const bool same_value = actual[name] == expected;
            CHECK(same_value);
            if (!same_value)
                std::cout << "  " << name << ": C# " << expected << ", C++ " << actual[name] << '\n';
            actual.erase(name);
        }

        // the reference lists every used cell, so all the others are untouched
        for (const auto& cell : actual)
        {
            const bool untouched = cell.second == "0";
            CHECK(untouched);
            if (!untouched)
                std::cout << "  " << cell.first << ": empty in C#, C++ " << cell.second << '\n';
        }
    }

    void test_program(const std::string& directory, const std::string& name)
    {
        std::cout << name << '\n';

        std::string program, log, state;
        const bool files_found = read_file(directory + "/" + name + ".asm", program)
            && read_file(directory + "/" + name + ".log", log)
            && read_file(directory + "/" + name + ".state", state);
        CHECK(files_found);
        if (!files_found)
            return;

        CompiledProgram* compiled = Compiler::getCompiledProgram(program);
        CHECK(compiled->Errors.empty());

        std::string output;
        {
            CapturedOutput captured;
            ProgramRunning running(compiled);   // owns the compiled program
            running.LoadProgToMemory();
            running.Run();
            output = captured.text();
        }

        const std::string prefix = "Notification, current operation: ";
        std::vector<std::string> messages = split_lines(output);
        for (std::string& message : messages)
            if (starts_with(message, prefix))
                message.erase(0, prefix.size());

        compare_logs(normalize(split_lines(log)), normalize(messages));
        compare_states(state, machine_state());
    }

} // namespace

int main(int argc, char* argv[])
{
    const std::string directory = argc > 1 ? argv[1] : "reference";

    for (const char* name : { "addition", "indexed_addressing", "shift_loop", "equality_loop", "array" })
        test_program(directory, name);

    return pemic::test::report("test_reference");
}
