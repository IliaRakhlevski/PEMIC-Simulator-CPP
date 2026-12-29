/**
 * @file test_help.cpp
 * @brief The programs from the pages of Help must do what the pages promise.
 *
 * The programs are taken from the pages themselves, so a page cannot become
 * wrong without a failed test.
 */

#include "check.hpp"
#include "remote.hpp"
#include "tests.hpp"

#include "../Assembler Program/InstructionTable.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

    std::string read_page(const std::string& directory, const std::string& page)
    {
        std::ifstream file(directory + "/" + page + ".html");
        const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        CHECK(!text.empty());
        if (text.empty())
            std::cout << "  no page " << page << '\n';
        return text;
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

    void run(const std::string& directory, const std::string& page, const Values& expected)
    {
        Remote remote(program_of(directory, page).c_str());
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));
        check_values(remote, page, expected);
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
}
