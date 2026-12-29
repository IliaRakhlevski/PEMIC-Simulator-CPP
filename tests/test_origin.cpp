/**
 * @file test_origin.cpp
 * @brief The answers to "Why does this element hold this value?", also after steps back.
 */

#include "check.hpp"
#include "remote.hpp"
#include "tests.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

    /** @brief Asks about elements and moves through a program. */
    struct Student
    {
        Remote remote;

        explicit Student(const std::string& text, std::size_t history = History::DEFAULT_LIMIT)
            : remote(text.c_str(), 1000000, history)
        {
        }

        OriginEvent ask(const std::string& element)
        {
            remote.send<SendOriginCommand>(element);
            CHECK(remote.wait([](const Event& event) { return std::holds_alternative<OriginEvent>(event); }));
            const auto* answer = remote.events.empty() ? nullptr : std::get_if<OriginEvent>(&remote.events.back());
            return answer ? *answer : OriginEvent{};
        }

        /** @brief The whole text of the answer. */
        std::string why(const std::string& element)
        {
            const OriginEvent answer = ask(element);
            return explain(answer.element.name, answer.element.value, answer.origin);
        }

        /** @brief Only the reason, without the moment. */
        std::string reason(const std::string& element)
        {
            const std::string text = why(element);
            return text.substr(0, text.find('\n'));
        }

        void commands(int count)
        {
            for (int i = 0; i < count; ++i)
                remote.forward(StepSize::COMMAND);
        }

        void back(StepSize size)
        {
            remote.send<BackCommand>(size);
            remote.state();
        }

        void run()
        {
            remote.send<RunCommand>();
            CHECK(remote.wait_for(RunStatus::FINISHED));
        }
    };

    void check_text(const std::string& actual, const std::string& expected)
    {
        CHECK(actual == expected);
        if (actual != expected)
            std::cout << "  " << actual << "\n  instead of: " << expected << '\n';
    }

    /** @brief One line is performed after A = 5 and X = 1. The answer is about one element. */
    void after(Student& student, const std::string& line, const std::string& element, const std::string& expected)
    {
        const std::string text = "100\n11\n90 5\n91 -3\n92 1\n93 0\n94 8388607\n95 31\n100 LDX 0 92\n101 LDA 0 90\n102 "
            + line + "\n103 HLT\n105 HLT";
        student.remote.load(text.c_str());
        student.commands(3);
        check_text(student.reason(element), expected);
    }

    const std::string addition = "100\n6\n98 2000\n99 1000\n100 LDA 98\n101 ADD 99\n102 STA 97\n103 HLT";

    void the_example_from_the_help()
    {
        Student student(addition);
        check_text(student.why("Register A"), "Nothing has come here since the program was loaded.");
        check_text(student.why("MemoryCell_98"), "It is a line of the program.");
        check_text(student.why("MemoryCell_97"), "Nobody has written to this cell.");

        student.commands(1);
        check_text(student.why("Register A"),
            "It came from register MBR.\nWhen: LDA 0 98 from cell 100 was performed, tick 7.");
        check_text(student.why("Register MAR"),
            "It is the address in the command LDA 0 98.\nWhen: LDA 0 98 from cell 100 was performed, tick 5.");
        check_text(student.why("Register IR"),
            "It came from register MBR.\nWhen: the command from cell 100 was fetched, tick 3.");

        student.commands(1);
        check_text(student.why("Register A"),
            "It came from Result in the ALU.\nWhen: ADD 0 99 from cell 101 was performed, tick 15.");
        check_text(student.reason("ALU Register Result"), "The ALU added 2000 and 1000.");

        student.commands(1);
        check_text(student.why("MemoryCell_97"),
            "It came from the data bus of the memory.\nWhen: STA 0 97 from cell 102 was performed, tick 23.");
    }

    void after_steps_back()
    {
        for (StepSize size : { StepSize::MOVEMENT, StepSize::TICK, StepSize::COMMAND })
        {
            const std::vector<std::string> elements = { "Register A", "Register PC", "Register MAR", "Register MBR",
                "Register IR", "Flag E", "Flag F", "Flag Z", "Memory Bus Data", "Memory Bus RW", "ALU Register Result",
                "MemoryCell_97", "MemoryCell_98" };
            Student student(addition);
            const auto all = [&] {
                std::vector<std::string> answers;
                for (const std::string& element : elements)
                    answers.push_back(student.why(element));
                return answers;
            };

            std::vector<std::vector<std::string>> answers = { all() };
            for (bool is_over = false; !is_over && answers.size() < 200; )
            {
                student.remote.forward(size);
                answers.push_back(all());
                is_over = student.remote.state().status == RunStatus::FINISHED;
            }
            CHECK(answers.size() > 4 && answers.size() < 200);

            // the last step finished the program without a movement
            const std::size_t skipped = size == StepSize::MOVEMENT ? 2 : 1;
            bool same = true;
            for (std::size_t i = answers.size() - skipped; i-- > 0; )
            {
                student.back(size);
                same = same && all() == answers[i];
            }
            CHECK(same);

            // and forward again
            for (std::size_t i = 1; i < answers.size(); ++i)
            {
                student.remote.forward(size);
                same = same && all() == answers[i];
            }
            CHECK(same);
        }
    }

    void calculations(Student& student)
    {
        after(student, "SUB 0 91", "ALU Register Result", "The ALU subtracted -3 from 5.");
        after(student, "CMP 0 91", "ALU Register Result", "The ALU compared 5 with -3: it subtracted -3 from 5.");
        after(student, "AND 0 91", "ALU Register Result", "The ALU did AND with the bits of 5 and -3.");
        after(student, "OR 0 91", "ALU Register Result", "The ALU did OR with the bits of 5 and -3.");
        after(student, "SHL", "ALU Register Result", "The ALU moved all the bits of 5 one place to the left.");
        after(student, "ADD 0 90", "ALU Register A", "It came from register A.");
        after(student, "ADD 0 90", "ALU Register MBR", "It came from register MBR.");
    }

    void flags_after_a_calculation(Student& student)
    {
        after(student, "CMP 0 90", "Flag Z", "The result of CMP is 0.");
        after(student, "ADD 0 90", "Flag Z", "The result of ADD is 10, not 0.");
        after(student, "AND 0 93", "Flag Z", "The result of AND is 0.");
        after(student, "OR 0 91", "Flag S", "The result of OR is -3, a negative number.");
        after(student, "SHL", "Flag S", "The result of SHL is 10, not a negative number.");
        after(student, "ADD 0 94", "Flag O", "The exact result of ADD does not fit into 24 bits.");
        after(student, "ADD 0 90", "Flag O", "The exact result of ADD fits into 24 bits.");
        after(student, "ADD 0 91", "Flag C", "The addition had a carry out of the highest bit.");
        after(student, "ADD 0 90", "Flag C", "The addition had no carry out of the highest bit.");
        after(student, "SUB 0 91", "Flag C", "The subtraction had to borrow for the highest bit.");
        after(student, "CMP 0 90", "Flag C", "The subtraction did not have to borrow for the highest bit.");
        after(student, "SHL", "Flag C", "The bit that left the register on the left was 0.");
        after(student, "AND 0 90", "Flag C", "AND always puts 0 here.");
        after(student, "OR 0 90", "Flag O", "OR always puts 0 here.");
    }

    void other_commands(Student& student)
    {
        after(student, "LDA 1 90", "Register MAR", "X and the address in the command LDA 1 90 together: 1 + 90.");
        after(student, "LDX 0 91", "Register X",
            "It came from register MBR. There it was -3, but only the lowest bits are taken.");
        after(student, "LDSW 0 95", "Flag M", "LDSW has loaded SW, and this flag is one of its bits.");
        after(student, "LDSW 0 95", "Register SW", "It came from register MBR.");
        after(student, "STSW 0 200", "Register SW", "SW is made of the flags M, Z, O, C and S.");
        after(student, "STSW 0 200", "Register MBR", "It came from register SW.");
        after(student, "STX 0 200", "Register MBR", "It came from register X.");
        after(student, "STA 0 200", "MemoryCell_200", "It came from the data bus of the memory.");
        after(student, "STA 0 200", "Memory Bus RW", "0 means: write to the memory.");
        after(student, "LDA 0 90", "Memory Bus RW", "1 means: read from the memory.");
        after(student, "LDA 0 90", "Memory Bus Data", "It came from cell 90.");
        after(student, "LDA 0 90", "Memory Bus Add", "It came from register MAR.");
        after(student, "JMP 105", "Register PC", "The jump JMP 105 has put its address here.");
        after(student, "JE 105", "Register PC",
            "The command was taken from the memory, so PC grew by 1. Now it shows the next command.");
        after(student, "OUT 2", "Port 2", "It came from the data bus of the ports.");
        after(student, "OUT 2", "IO Bus RW", "0 means: write to a port.");
        after(student, "IN 2", "IO Bus RW", "1 means: read from a port.");
        after(student, "IN 2", "IO Bus Data", "It came from port 2.");
        after(student, "LDA 0 90", "Flag E", "The command is over.");
        after(student, "LDA 0 90", "Flag F", "The command is over. Next, a new one is fetched.");
    }

    void the_beginning_of_a_run()
    {
        Student student(addition);
        student.remote.forward(StepSize::MOVEMENT);
        check_text(student.why("Register PC"), "The program begins at this address.");
        for (int i = 0; i < 2; ++i)
            student.remote.forward(StepSize::MOVEMENT);
        check_text(student.why("Flag F"), "Every run begins with fetching a command.");
    }

    void an_interrupt()
    {
        Student student("100\n5\n5 200\n99 7\n100 LDA 99\n101 HLT\n200 IRET");
        student.remote.send<ChangeByHandCommand>(InterruptInput{ 5, true });
        check_text(student.why("Register INT"), "You changed it by hand.");

        student.commands(2);   // LDA and the interrupt cycle
        check_text(student.why("Register PC"),
            "It came from register MBR. It is the address of the interrupt procedure.\nWhen: an interrupt began, tick 12.");
        check_text(student.reason("Register ICODE"), "It is the lowest number of the interrupts that wait.");
        check_text(student.reason("Register INT"),
            "The CPU has accepted an interrupt, so this interrupt does not wait any more.");
        check_text(student.reason("Flag M"), "An interrupt procedure begins. Other interrupts must wait.");
        check_text(student.reason("Flag F"),
            "The address of the interrupt procedure is in PC. Next, its first command is fetched.");
        check_text(student.reason("Register MAR"), "It came from register ICODE.");

        student.commands(1);   // IRET
        check_text(student.reason("Register PC"),
            "It came from register MBR. It is the address to return to after the interrupt.");
        check_text(student.reason("Register MAR"), "Cell 256 keeps the address to return to after an interrupt.");
        check_text(student.reason("Flag M"), "IRET ends the interrupt procedure.");
    }

    void changes_by_hand()
    {
        const std::string by_hand = "You changed it by hand.";
        Student student(addition);
        student.commands(3);
        const std::string before = student.why("MemoryCell_97");

        AssemblerLine cell;
        cell.location = 97;
        cell.content = Word::fromNumber(5);
        student.remote.send<ChangeByHandCommand>(std::vector<AssemblerLine>{ cell });
        student.remote.send<ChangeByHandCommand>(PortInput{ 1, 7 });
        check_text(student.why("MemoryCell_97"), by_hand);
        check_text(student.why("Port 1"), by_hand);

        student.remote.forward(StepSize::TICK);
        student.back(StepSize::TICK);
        check_text(student.why("MemoryCell_97"), by_hand);

        student.back(StepSize::MOVEMENT);
        student.back(StepSize::COMMAND);
        check_text(student.why("Port 1"), "Nothing has come here since the program was loaded.");
        student.commands(1);
        check_text(student.why("MemoryCell_97"), before);
    }

    /** @brief Many movements are lost on the way to the window, the answer must not be. */
    void at_full_speed()
    {
        Remote remote("100\n6\n90 0\n91 1\n100 LDA 90\n101 ADD 91\n102 STA 90\n103 JMP 100", 50);
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::RUNNING));
        remote.send<SendOriginCommand>("Register IR");
        CHECK(remote.wait([](const Event& event) {
            const auto* answer = std::get_if<OriginEvent>(&event);
            return answer && answer->element.name == "Register IR";
        }));
    }

    /** @brief An answer does not depend on the number of ticks one can go back. */
    void older_than_the_history()
    {
        Student student("100\n3\n90 3\n100 LDX 90\n101 JMP 101", 4);
        student.commands(8);
        check_text(student.why("Register X"),
            "It came from register MBR.\nWhen: LDX 0 90 from cell 100 was performed, tick 7.");
    }

    void a_new_program_and_a_wrong_name()
    {
        Student student(addition);
        student.run();
        student.remote.load(addition.c_str());
        check_text(student.why("Register A"), "Nothing has come here since the program was loaded.");
        check_text(student.why("MemoryCell_97"), "Nobody has written to this cell.");

        student.remote.send<SendOriginCommand>("Register Q");   // no answer, and the next one is about A
        CHECK(student.ask("Register A").element.name == "Register A");
    }

} // namespace

void test_origin()
{
    the_example_from_the_help();
    after_steps_back();
    {
        Student student(addition);   // one computer for all: a new one takes long
        calculations(student);
        flags_after_a_calculation(student);
        other_commands(student);
    }
    the_beginning_of_a_run();
    an_interrupt();
    changes_by_hand();
    at_full_speed();
    older_than_the_history();
    a_new_program_and_a_wrong_name();
}
