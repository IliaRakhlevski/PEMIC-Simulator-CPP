/**
 * @file test_help.cpp
 * @brief The programs from Help and from the guide must do what is promised there.
 *
 * The programs are taken from the pages themselves, so a page cannot become
 * wrong without a failed test.
 */

#include "check.hpp"
#include "remote.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/InstructionTable.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

    std::string read_file(const std::string& path)
    {
        std::ifstream file(path);
        const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        CHECK(!text.empty());
        if (text.empty())
            std::cout << "  no file " << path << '\n';
        return text;
    }

    std::string read_page(const std::string& directory, const std::string& page)
    {
        return read_file(directory + "/" + page + ".html");
    }

    /** @brief What is written between <pre> and </pre>. */
    std::string program_of(const std::string& directory, const std::string& page)
    {
        const std::string text = read_page(directory, page);
        const std::size_t begin = text.find("<pre>");
        const std::size_t end = text.find("</pre>");
        CHECK(begin != std::string::npos && end != std::string::npos);
        return end != std::string::npos ? text.substr(begin + 5, end - begin - 5) : "";
    }

    using Values = std::vector<std::pair<std::string, std::string>>;

    void check_values(Remote& remote, const std::string& page, const Values& expected)
    {
        const StateEvent state = remote.state();
        for (const auto& [name, value] : expected)
        {
            CHECK(value_of(state, name) == value);
            if (value_of(state, name) != value)
                std::cout << "  " << page << ": " << name << " = " << value_of(state, name) << '\n';
        }
    }

    void run_program(const std::string& program, const std::string& page, const Values& expected)
    {
        Remote remote(program.c_str());
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));
        check_values(remote, page, expected);
    }

    void run(const std::string& directory, const std::string& page, const Values& expected)
    {
        run_program(program_of(directory, page), page, expected);
    }

    /** @brief The page says that the loop does not end by itself. */
    void the_loop_with_an_interrupt(const std::string& directory)
    {
        Remote remote(program_of(directory, "example-5").c_str());
        for (int i = 0; i < 20; ++i)
            remote.forward(StepSize::COMMAND);
        check_values(remote, "example-5", { { "MemoryCell_98", "0" } });
        CHECK(only<StateEvent>(remote.events).back().status == RunStatus::PAUSED);

        remote.send<ChangeByHandCommand>(InterruptInput{ 1, true });
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));
        check_values(remote, "example-5",
            { { "MemoryCell_98", "1" }, { "MemoryCell_97", "1" }, { "Register A", "1" }, { "Flag M", "0" } });
    }

    void ports_and_interrupts(const std::string& directory)
    {
        Remote remote(program_of(directory, "example-7").c_str());
        remote.send<ChangeByHandCommand>(PortInput{ 0, 100 });
        remote.send<ChangeByHandCommand>(PortInput{ 1, 200 });
        for (int i = 0; i < 5; ++i)
            remote.forward(StepSize::COMMAND);
        remote.send<ChangeByHandCommand>(InterruptInput{ 2, true });
        remote.send<ChangeByHandCommand>(InterruptInput{ 3, true });
        for (int i = 0; i < 20; ++i)
            remote.forward(StepSize::COMMAND);
        check_values(remote, "example-7", { { "Port 3", "44" }, { "MemoryCell_102", "100" },
            { "MemoryCell_103", "200" }, { "Register PC", "100" }, { "Flag M", "0" } });
        CHECK(only<StateEvent>(remote.events).back().status == RunStatus::PAUSED);
    }

    void every_command_has_a_page(const std::string& directory)
    {
        const std::string contents = read_page(directory, "contents");
        int count = 0;
        for (int opcode = 0; opcode < 256; ++opcode)
            if (const Instruction* instruction = InstructionTable::findByOpcode(static_cast<Opcode>(opcode)))
            {
                std::string page = "command-";
                for (const char letter : std::string(instruction->name))
                    page += static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
                CHECK(!read_page(directory, page).empty());
                CHECK(contents.find("\"" + page + ".html\"") != std::string::npos);
                ++count;
            }
        CHECK(count == 20);
    }

    /** @brief Whoever gets the program must also get the licenses of Qt and of what is inside it. */
    void the_licenses_are_there(const std::string& directory)
    {
        const std::string about = read_page(directory, "about");
        for (const std::string name : { "LICENSE.txt", "licenses/LGPL-3.0.txt", "licenses/GPL-3.0.txt", "licenses/THIRD_PARTY_LICENSES.txt" })
        {
            CHECK(about.find("\"" + name + "\"") != std::string::npos);
            CHECK(std::ifstream(directory + "/../../" + name).good());
        }
    }

    /** @brief The version is written twice: for the build and on the page About. */
    void the_version_is_the_same(const std::string& directory)
    {
        std::ifstream file(directory + "/../../CMakeLists.txt");
        const std::string build((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        const std::string before = "project(pemic_simulator VERSION ";
        const std::size_t begin = build.find(before);
        CHECK(begin != std::string::npos);
        if (begin == std::string::npos)
            return;

        const std::size_t number = begin + before.size();
        const std::string version = build.substr(number, build.find(' ', number) - number);
        CHECK(read_page(directory, "about").find("Version " + version + "<br>") != std::string::npos);
    }

    /** @brief The program of the guide that begins with this comment. */
    std::string program_of_guide(const std::string& guide, const std::string& comment)
    {
        const std::size_t begin = guide.find("```\n; " + comment + "\n");
        const std::size_t end = begin != std::string::npos ? guide.find("\n```", begin + 3) : begin;
        CHECK(end != std::string::npos);
        if (end == std::string::npos)
        {
            std::cout << "  no program in the guide: " << comment << '\n';
            return "";
        }
        return guide.substr(begin + 4, end - begin - 4);
    }

    std::string replaced(std::string text, const std::string& from, const std::string& to)
    {
        const std::size_t place = text.find(from);
        CHECK(place != std::string::npos);
        return place != std::string::npos ? text.replace(place, from.size(), to) : text;
    }

    void programs_of_the_guide(const std::string& guide)
    {
        const auto check = [](const std::string& program, const std::string& cell, const std::string& value)
        {
            run_program(program, "guide", { { "MemoryCell_" + cell, value } });
        };

        const std::string adding = program_of_guide(guide, "Adds two numbers");
        check(adding, "100", "3000");
        check(replaced(adding, "2000", "7"), "100", "1007");

        check(program_of_guide(guide, "50 + 30 - 20"), "93", "60");
        check(program_of_guide(guide, "100 - 30 - 30"), "95", "40");

        const std::string greater = program_of_guide(guide, "The greater of two numbers");
        check(greater, "92", "40");
        check(replaced(greater, "90 25", "90 70"), "92", "70");
        check(replaced(greater, "JG", "JL"), "92", "25");

        const std::string sum = program_of_guide(guide, "1 + 2 + 3 + 4 + 5");
        run_program(sum, "guide", { { "MemoryCell_90", "15" }, { "MemoryCell_91", "6" } });
        check(replaced(sum, "93 5", "93 100"), "90", "5050");

        check(program_of_guide(guide, "7 * 6"), "90", "42");

        check(program_of_guide(guide, "The sum of an array"), "90", "32");
        check(program_of_guide(guide, "The greatest number of an array"), "90", "10");
    }

    /** @brief The parts of a row of a table: "| a | b |" gives a and b. */
    std::vector<std::string> cells_of_row(const std::string& row)
    {
        std::vector<std::string> cells;
        std::istringstream stream(row.substr(1));
        for (std::string cell; std::getline(stream, cell, '|');)
            cells.push_back(cell);
        return cells;
    }

    /** @brief Everything that is written between `backquotes`. */
    std::vector<std::string> quoted(const std::string& text)
    {
        std::vector<std::string> found;
        std::size_t begin = text.find('`');
        while (begin != std::string::npos)
        {
            const std::size_t end = text.find('`', begin + 1);
            CHECK(end != std::string::npos);
            if (end == std::string::npos)
                break;
            found.push_back(text.substr(begin + 1, end - begin - 1));
            begin = text.find('`', end + 1);
        }
        return found;
    }

    /** @brief "cell 99 = 5" of the guide gives the name of the element in the simulator and its value. */
    std::pair<std::string, std::string> element_and_value(const std::string& text)
    {
        const std::size_t sign = text.find(" = ");
        CHECK(sign != std::string::npos);
        if (sign == std::string::npos)
            return {};
        const std::string name = text.substr(0, sign);
        const std::string value = text.substr(sign + 3);
        if (name.rfind("cell ", 0) == 0)
            return { "MemoryCell_" + name.substr(5), value };
        if (name.rfind("port ", 0) == 0)
            return { "Port " + name.substr(5), value };
        if (name == "A" || name == "X" || name == "PC")
            return { "Register " + name, value };
        return { "Flag " + name, value };
    }

    /**
     * @brief One row "command | before | after" of the guide.
     *
     * Four commands far from the example prepare A, X and the flags, and the last of them jumps to
     * the example in cell 120.
     */
    void check_example(const std::string& command, const std::string& before, const std::string& after)
    {
        std::string a = "0";
        std::string x = "0";
        int flags = 0;
        std::vector<std::string> lines;
        std::vector<PortInput> ports;
        for (const std::string& text : quoted(before))
        {
            const auto [name, value] = element_and_value(text);
            if (name == "Register A")
                a = value;
            else if (name == "Register X")
                x = value;
            else if (name.rfind("Flag ", 0) == 0)
                flags |= std::stoi(value) << std::string("SCOZM").find(name.back());
            else if (name.rfind("Port ", 0) == 0)
                ports.push_back({ std::stoi(name.substr(5)), std::stoi(value) });
            else
                lines.push_back(name.substr(std::string("MemoryCell_").size()) + " " + value);
        }
        for (const std::string& line : { std::string("1000 LDX 1011"), std::string("1001 LDA 1010"), std::string("1002 LDSW 1012"),
                 std::string("1003 JMP 120"), "1010 " + a, "1011 " + x, "1012 " + std::to_string(flags), "120 " + command })
            lines.push_back(line);

        std::string program = "1000\n" + std::to_string(lines.size());
        for (const std::string& line : lines)
            program += "\n" + line;

        Remote remote(program.c_str());
        for (const PortInput& port : ports)
            remote.send<ChangeByHandCommand>(port);
        for (int i = 0; i < 5; ++i)
            remote.forward(StepSize::COMMAND);

        const std::vector<std::string> results = quoted(after);
        if (results.empty())   // HLT
            CHECK(only<StatusEvent>(remote.events).back().status == RunStatus::FINISHED);

        Values expected;
        for (const std::string& result : results)
            expected.push_back(element_and_value(result));
        check_values(remote, "guide, " + command, expected);
    }

    /** @brief What the guide promises about every command, in the tables "Example, Before, After". */
    void examples_of_the_guide(const std::string& guide)
    {
        std::set<std::string> commands;
        bool in_table = false;
        std::istringstream stream(guide);
        for (std::string line; std::getline(stream, line);)
        {
            if (line == "| Example | Before | After |")
                in_table = true;
            else if (line.empty() || line[0] != '|')
                in_table = false;
            else if (in_table && line.rfind("|---", 0) != 0)
            {
                const std::vector<std::string> cells = cells_of_row(line);
                CHECK(cells.size() == 3 && quoted(cells[0]).size() == 1);
                if (cells.size() != 3 || quoted(cells[0]).size() != 1)
                    continue;
                const std::string command = quoted(cells[0])[0];
                commands.insert(command.substr(0, command.find(' ')));
                check_example(command, cells[1], cells[2]);
            }
        }
        CHECK(commands.size() == 20);
    }

    /** @brief The lines of a small example without the first address and the number of lines: both are added. */
    std::string whole_program(const std::string& lines)
    {
        std::string first;
        int count = 0;
        std::istringstream stream(lines);
        for (std::string line; std::getline(stream, line);)
        {
            std::istringstream words(line);
            std::string address, value;
            if (!(words >> address >> value))
                continue;
            ++count;
            if (first.empty() && std::isalpha(static_cast<unsigned char>(value[0])))
                first = address;
        }
        return first + "\n" + std::to_string(count) + "\n" + lines;
    }

    /** @brief The small program of every command: "**Example.** ... **Result:** `A = 8`". */
    void small_programs_of_the_guide(const std::string& guide)
    {
        std::set<std::string> commands;
        std::size_t place = guide.find("**Example.**");
        while (place != std::string::npos)
        {
            const std::size_t heading = guide.rfind("\n#### ", place) + 6;
            const std::string command = guide.substr(heading, guide.find(':', heading) - heading);
            const std::size_t begin = guide.find("```\n", place);
            const std::size_t end = guide.find("\n```", begin + 3);
            const std::size_t result = guide.find("**Result:**", place);
            const std::size_t next = guide.find("**Example.**", place + 1);
            CHECK(end != std::string::npos && result != std::string::npos && end < result && result < next);
            if (end == std::string::npos || result == std::string::npos)
                return;

            const std::string lines = guide.substr(begin + 4, end - begin - 4);
            CHECK(lines.find(" " + command) != std::string::npos);
            commands.insert(command);

            Remote remote(whole_program(lines).c_str());
            for (const std::string& text : quoted(guide.substr(place, begin - place)))
                if (text.rfind("port ", 0) == 0)
                {
                    const auto [name, value] = element_and_value(text);
                    remote.send<ChangeByHandCommand>(PortInput{ std::stoi(name.substr(5)), std::stoi(value) });
                }

            if (lines.rfind("1 200\n", 0) == 0)   // it waits for interrupt 1
            {
                remote.forward(StepSize::COMMAND);
                remote.send<ChangeByHandCommand>(InterruptInput{ 1, true });
                for (int i = 0; i < 10; ++i)
                    remote.forward(StepSize::COMMAND);
            }
            else
            {
                remote.send<RunCommand>();
                CHECK(remote.wait_for(RunStatus::FINISHED));
            }

            Values expected;
            for (const std::string& text : quoted(guide.substr(result, guide.find('\n', result) - result)))
                expected.push_back(element_and_value(text));
            CHECK(!expected.empty());
            check_values(remote, "guide, the example of " + command, expected);
            place = next;
        }
        CHECK(commands.size() == 20);
    }

    /** @brief The guide sends the reader to every example of Help by its name. */
    void examples_of_help_in_the_guide(const std::string& directory, const std::string& guide)
    {
        const std::string contents = read_page(directory, "contents");
        for (int number = 1; number <= 7; ++number)
        {
            const std::string link = "\"example-" + std::to_string(number) + ".html\">";
            const std::size_t begin = contents.find(link);
            CHECK(begin != std::string::npos);
            if (begin == std::string::npos)
                continue;
            const std::size_t name = begin + link.size();
            CHECK(guide.find("**" + contents.substr(name, contents.find('<', name) - name) + "**") != std::string::npos);
        }
    }

    /** @brief The guide says that at the end of FETCH both E and F are 1 for a moment. */
    void flags_e_and_f_of_the_guide()
    {
        Remote remote("100\n1\n100 HLT");
        for (int i = 0; i < 30 && value_of(remote.state(), "Flag E") != "1"; ++i)
            remote.forward(StepSize::MOVEMENT);
        check_values(remote, "guide, E and F", { { "Flag E", "1" }, { "Flag F", "1" } });
        remote.forward(StepSize::MOVEMENT);
        check_values(remote, "guide, E and F", { { "Flag E", "1" }, { "Flag F", "0" } });
    }

    void ports_of_the_guide(const std::string& guide)
    {
        const auto check = [](const std::string& program, const std::vector<PortInput>& ports, int steps, const Values& expected)
        {
            Remote remote(program.c_str());
            for (const PortInput& port : ports)
                remote.send<ChangeByHandCommand>(port);
            for (int i = 0; i < steps; ++i)
                remote.forward(StepSize::COMMAND);
            check_values(remote, "guide", expected);
        };

        const std::string twice = program_of_guide(guide, "Port 1 = port 0 * 2");
        check(twice, { { 0, 21 } }, 4, { { "Port 1", "42" }, { "Register PC", "100" } });
        check(twice, { { 0, 200 } }, 4, { { "Port 1", "144" } });

        const std::string sum = program_of_guide(guide, "Port 2 = port 0 + port 1");
        check(sum, { { 0, 30 }, { 1, 12 } }, 6, { { "Port 2", "42" }, { "Register PC", "100" } });
    }

    void interrupts_of_the_guide(const std::string& guide)
    {
        for (const std::string name : { "Interrupt 1 counts in port 3", "Interrupt 1 counts, interrupt 2 begins again" })
        {
            Remote remote(program_of_guide(guide, name).c_str());
            const auto interrupt = [&remote](int number)
            {
                remote.send<ChangeByHandCommand>(InterruptInput{ number, true });
                for (int i = 0; i < 15; ++i)
                    remote.forward(StepSize::COMMAND);
            };

            remote.forward(StepSize::COMMAND);
            for (int i = 0; i < 3; ++i)
                interrupt(1);
            check_values(remote, name, { { "Port 3", "3" }, { "MemoryCell_90", "3" }, { "Register A", "0" }, { "Flag M", "0" },
                { "Register PC", "100" } });
            if (name.find("again") == std::string::npos)
                continue;

            interrupt(2);
            check_values(remote, name, { { "Port 3", "0" }, { "Flag M", "0" }, { "Register PC", "100" } });
            interrupt(1);
            check_values(remote, name, { { "Port 3", "1" } });
        }
    }

    /** @brief The table of mistakes in the guide: the line and what the compiler says about it. */
    void mistakes_of_the_guide(const std::string& guide)
    {
        const std::vector<std::pair<std::string, std::string>> mistakes = {
            { "101 AD 91", "First operand must be command" },
            { "100 LDA", "Command has parameters" },
            { "LDA 90", "Command location error" },
            { "100 LDA 90 ; first", "Wrong number of operands" } };
        for (const auto& [line, message] : mistakes)
        {
            CHECK(guide.find("| `" + line + "` | " + message + " |") != std::string::npos);
            const CompiledProgram compiled = Compiler::getCompiledProgram("100\n1\n" + line);
            CHECK(compiled.errors.size() == 1 && compiled.errors[0].text.find(message) != std::string::npos);
        }

        const std::string count = "Number of lines doesn't match the second line parameter";
        CHECK(guide.find(count) != std::string::npos);
        const CompiledProgram compiled = Compiler::getCompiledProgram("100\n2\n100 HLT");
        CHECK(compiled.errors.size() == 1 && compiled.errors[0].text.find(count) != std::string::npos);
    }

} // namespace

void test_help(const std::string& directory)
{
    every_command_has_a_page(directory);
    the_licenses_are_there(directory);
    the_version_is_the_same(directory);
    run(directory, "program", { { "MemoryCell_99", "10" } });
    run(directory, "example-1", { { "Register A", "3000" }, { "MemoryCell_100", "3000" } });
    run(directory, "example-2", { { "Register X", "110" }, { "MemoryCell_112", "100" } });
    run(directory, "example-3", { { "Register A", "80" }, { "MemoryCell_98", "10" } });
    run(directory, "example-4", { { "MemoryCell_106", "20" }, { "Flag Z", "1" } });
    the_loop_with_an_interrupt(directory);
    run(directory, "example-6", { { "MemoryCell_110", "JMP 100" }, { "MemoryCell_111", "1" },
        { "MemoryCell_112", "2" }, { "MemoryCell_119", "9" }, { "MemoryCell_120", "10" }, { "MemoryCell_121", "(empty)" } });
    ports_and_interrupts(directory);

    const std::string guide = read_file(directory + "/../../docs/guide/guide.md");
    programs_of_the_guide(guide);
    mistakes_of_the_guide(guide);
    examples_of_the_guide(guide);
    small_programs_of_the_guide(guide);
    flags_e_and_f_of_the_guide();
    examples_of_help_in_the_guide(directory, guide);
    ports_of_the_guide(guide);
    interrupts_of_the_guide(guide);
}
