/**
 * @file test_history.cpp
 * @brief Steps back: after them everything must be as it was, including the log.
 */

#include "check.hpp"
#include "remote.hpp"
#include "tests.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace {

    /** @brief One line for every command of PEMIC. X is 1, A is 5, and 5 was compared with -3. */
    const std::vector<std::string> all_commands = {
        "ADD 1 90", "AND 0 91", "CMP 0 90", "HLT", "IN 2", "IRET", "JE 105", "JG 105", "JL 105", "JMP 105",
        "LDA 1 90", "LDX 0 90", "LDSW 0 90", "OR 0 91", "OUT 2", "SHL", "STA 1 199", "STSW 0 200", "STX 0 200", "SUB 0 91" };

    /** @brief The command is the fourth one; cell 200 is empty before it. */
    std::string program_with(const std::string& command)
    {
        return "100\n10\n90 5\n91 -3\n92 1\n256 105\n100 LDX 0 92\n101 LDA 0 90\n102 CMP 0 91\n103 "
            + command + "\n104 STA 0 90\n105 HLT";
    }

    // --- the memento itself, without a thread ---

    std::vector<std::string> everything(const Computer& computer, const ProgramRunning& program)
    {
        std::vector<std::string> values;
        for (const ComputerLogicElement* element : computer.getElements())
            values.push_back(element->getElementName() + " = " + element->getValueText());
        for (int address = 0; address < 300; ++address)      // the programs use only these
            if (!computer.m_Memory.getCell(address).getValue().isEmpty())
                values.push_back(std::to_string(address) + " = " + computer.m_Memory.getCell(address).getValueText());

        const ControlUnit& cpu = program.getControlUnit();
        values.push_back(std::to_string(cpu.getCounter()) + " " + std::to_string(cpu.getTickCount())
            + (cpu.isHalted() ? " halted" : "") + (program.isStopped() ? " stopped" : ""));
        return values;
    }

    /** @brief Goes to the end, back to the beginning and to the end again. */
    void check_mementos(const std::string& name, const std::string& text,
                        const std::function<void(Computer&)>& prepare = [](Computer&) {})
    {
        Computer computer;
        CompiledProgram compiled = Compiler::getCompiledProgram(text);
        CHECK(compiled.errors.empty());
        ProgramRunning program(computer, std::move(compiled));
        program.loadProgToMemory();
        prepare(computer);

        std::vector<std::vector<std::string>> states;
        std::vector<ProgramRunning::Memento> mementos;
        do
        {
            if (!mementos.empty())
                program.completeMemento(mementos.back());
            states.push_back(everything(computer, program));
            mementos.push_back(program.createMemento());
            program.tick();
        } while (!program.isStopped() && states.size() < 200);
        program.completeMemento(mementos.back());
        const auto last = everything(computer, program);

        bool same = states.size() > 1;
        for (std::size_t i = states.size(); i-- > 0; )
        {
            program.restore(mementos[i]);
            same = same && everything(computer, program) == states[i];
        }
        for (std::size_t i = 0; i < states.size(); ++i)
        {
            same = same && everything(computer, program) == states[i];
            program.tick();
        }
        same = same && everything(computer, program) == last;
        CHECK(same);
        if (!same)
            std::cout << "  " << name << '\n';
    }

    void a_memento_restores_everything()
    {
        for (const std::string& command : all_commands)
            check_mementos(command, program_with(command));

        // an interrupt changes INT and cell 256, and IRET comes back
        check_mementos("interrupt", "100\n5\n5 200\n99 7\n100 LDA 99\n101 HLT\n200 IRET",
            [](Computer& computer) { computer.m_RegINT.setValue(5, true); });
        // the program changes itself, one cell many times
        check_mementos("loop", "100\n7\n97 3\n98 0\n99 1\n100 LDA 98\n101 ADD 99\n102 STA 98\n103 JMP 100");
    }

    /** @brief The newest change is cancelled first, or the cell would get a value from the middle. */
    void a_cell_changed_twice()
    {
        Computer computer;
        computer.m_Memory.setCellValue(7, Word::fromNumber(1));
        computer.m_Memory.startRecording();
        computer.m_Memory.setCellValue(7, Word::fromNumber(2));
        computer.m_Memory.setCellValue(7, Word::fromNumber(3));
        computer.m_Memory.undo(computer.m_Memory.takeChanges());
        CHECK(computer.m_Memory.getCell(7).getValueText() == "1");
        CHECK(computer.m_Memory.takeChanges().empty());
    }

    // --- through the channel ---

    /** @brief What the other side has on its screen. */
    struct Screen
    {
        std::vector<std::pair<std::uint64_t, std::string>> log;   ///< The tick and the text.
        std::uint64_t tick = 0;
        std::string last_target;                                  ///< Lit in red.

        void show(const std::vector<Event>& events)
        {
            for (const Event& event : events)
            {
                if (const auto* text = std::get_if<TextEvent>(&event))
                    log.emplace_back(tick, text->text);
                if (const auto* started = std::get_if<TickStarted>(&event))
                {
                    tick = started->number;
                    last_target.clear();
                }
                if (const auto* movement = std::get_if<MovementEvent>(&event))
                    last_target = movement->to.name;
                if (const auto* change = std::get_if<ChangedByHand>(&event))
                {
                    log.emplace_back(tick, change->text);
                    last_target = change->elements.size() == 1 ? change->elements[0].name : "";
                }
                if (const auto* cancelled = std::get_if<TicksCancelled>(&event))
                {
                    while (!log.empty() && log.back().first >= cancelled->firstTick)
                        log.pop_back();
                    tick = 0;
                    last_target.clear();
                }
                if (const auto* state = std::get_if<StateEvent>(&event))
                    if (state->status == RunStatus::READY)
                        *this = Screen{};
            }
        }

        bool operator==(const Screen& other) const
        {
            return log == other.log && tick == other.tick && last_target == other.last_target;
        }
    };

    /** @brief A place in a run: what the computer holds and what is seen. */
    struct Place
    {
        StateEvent state;
        Screen screen;

        bool operator==(const Place& other) const
        {
            const auto equal = [](const ElementValue& a, const ElementValue& b) {
                return a.name == b.name && a.value == b.value && a.bits == b.bits;
            };
            return state.status == other.state.status && state.cycle == other.state.cycle
                && state.time == other.state.time && state.tickCount == other.state.tickCount
                && state.commandAddress == other.state.commandAddress
                && std::equal(state.values.begin(), state.values.end(),
                              other.state.values.begin(), other.state.values.end(), equal)
                && screen == other.screen;
        }
    };

    /** @brief Asks for the state and tells when the answer has been sent. */
    class Question : public Command
    {
    public:
        explicit Question(std::shared_ptr<ThreadSafeQueue<bool>> queue) : answered(std::move(queue)) {}

        void execute(ICommandTarget& target) override
        {
            target.sendState();
            answered->push(true);
        }

    private:
        std::shared_ptr<ThreadSafeQueue<bool>> answered;
    };

    class Walker
    {
    public:
        Remote remote;
        Screen screen;

        explicit Walker(const std::string& text, std::size_t history = History::DEFAULT_LIMIT)
            : remote(text.c_str(), 1000000, history)
        {
            CHECK(remote.wait([](const Event& event) { return std::holds_alternative<StateEvent>(event); }));
        }

        Place forward(StepSize size)
        {
            screen.show(remote.forward(size));
            return place();
        }

        Place back(StepSize size)
        {
            remote.send<BackCommand>(size);
            return place();
        }

        Place write(std::vector<AssemblerLine> cells) { return input(std::move(cells)); }

        Place input(HandInput what)
        {
            remote.send<ChangeByHandCommand>(std::move(what));
            return place();
        }

        /** @brief Reads all that has been sent, up to the answer to this question. */
        Place place()
        {
            const auto answered = std::make_shared<ThreadSafeQueue<bool>>();
            remote.send<Question>(answered);
            CHECK(answered->waitPopFor(patience).has_value());

            auto batch = remote.channel.events.takeAll();
            remote.events.assign(batch.values.begin(), batch.values.end());
            screen.show(remote.events);
            const auto states = only<StateEvent>(remote.events);
            CHECK(!states.empty());
            return { states.empty() ? StateEvent{} : states.back(), screen };
        }

        /** @brief All places to the end of the program. */
        std::vector<Place> walk(StepSize size)
        {
            std::vector<Place> places = { place() };
            while (places.back().state.status != RunStatus::FINISHED && places.size() < 500)
                places.push_back(forward(size));
            return places;
        }

        std::size_t count_cancelled() const { return only<TicksCancelled>(remote.events).size(); }
    };

    void every_movement_of_every_command()
    {
        for (const std::string& command : all_commands)
        {
            Walker walker(program_with(command));
            for (int i = 0; i < 3; ++i)
                walker.forward(StepSize::COMMAND);
            const std::vector<Place> places = walker.walk(StepSize::MOVEMENT);

            // The last step finished the program without a movement, so the first
            // step back cancels the movement before it
            bool same = places.size() > 10;
            for (std::size_t i = places.size() - 2; i-- > 0; )
                same = same && walker.back(StepSize::MOVEMENT) == places[i];
            for (std::size_t i = 1; i < places.size(); ++i)
                same = same && walker.forward(StepSize::MOVEMENT) == places[i];
            CHECK(same);
            if (!same)
                std::cout << "  " << command << '\n';
        }
    }

    void to_the_beginning(StepSize size)
    {
        Walker walker("100\n6\n98 2000\n99 1000\n100 LDA 0 98\n101 ADD 0 99\n102 STA 0 97\n103 HLT");
        const std::vector<Place> places = walker.walk(size);
        const std::size_t skipped = size == StepSize::MOVEMENT ? 2 : 1;   // the end without a movement
        for (std::size_t i = places.size() - skipped; i-- > 0; )
            CHECK(walker.back(size) == places[i]);
        CHECK(places[0].state.status == RunStatus::READY);
        CHECK(value_of(walker.place().state, "MemoryCell_97") == "(empty)");

        walker.back(size);                               // nowhere to go
        CHECK(walker.place() == places[0]);
        for (std::size_t i = 1; i < places.size(); ++i)
            CHECK(walker.forward(size) == places[i]);
    }

    void a_program_that_ends_without_hlt()
    {
        Walker walker("100\n3\n98 5\n100 LDA 0 98\n101 STA 0 97");
        const std::vector<Place> places = walker.walk(StepSize::COMMAND);
        CHECK(places.size() == 4);                       // the last one finds no command
        CHECK(walker.back(StepSize::COMMAND) == places[2]);
        CHECK(walker.back(StepSize::COMMAND) == places[1]);
    }

    void an_error_can_be_cancelled()
    {
        Walker walker("100\n2\n99 5\n100 LDA 0 98");     // the cell is empty
        std::vector<Place> places = walker.walk(StepSize::TICK);
        CHECK(places.back().state.status == RunStatus::FINISHED);
        CHECK(walker.back(StepSize::TICK) == places[places.size() - 2]);
    }

    void from_the_middle()
    {
        Walker walker(program_with("ADD 0 91"));
        const Place first = walker.forward(StepSize::COMMAND);
        const Place tick = walker.forward(StepSize::TICK);
        walker.forward(StepSize::MOVEMENT);
        walker.forward(StepSize::MOVEMENT);              // two of the five movements of t1

        CHECK(walker.back(StepSize::TICK) == tick);      // to the beginning of t1
        walker.forward(StepSize::MOVEMENT);
        walker.forward(StepSize::MOVEMENT);
        CHECK(walker.back(StepSize::COMMAND) == first);  // to the beginning of the command
        CHECK(walker.forward(StepSize::TICK) == tick);
    }

    /** @brief A tick that is only waiting for its first movement was not seen, so it is not a step. */
    void a_pause_between_ticks()
    {
        Walker walker(program_with("SHL"));
        const Place first = walker.forward(StepSize::COMMAND);
        walker.remote.send<SetDelayCommand>(endless);
        walker.remote.send<RunCommand>();                // t0 at once, then t1 waits
        CHECK(walker.remote.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));
        walker.remote.send<PauseCommand>();
        CHECK(walker.remote.wait_for(RunStatus::PAUSED));
        walker.screen.show(walker.remote.events);
        CHECK(walker.back(StepSize::TICK) == first);
    }

    void not_while_it_runs()
    {
        Walker walker("100\n1\n100 JMP 100");
        walker.back(StepSize::TICK);                     // not started
        CHECK(walker.count_cancelled() == 0);

        walker.remote.send<SetDelayCommand>(endless);
        walker.remote.send<RunCommand>();
        walker.back(StepSize::TICK);
        CHECK(walker.count_cancelled() == 0);
        CHECK(walker.place().state.status == RunStatus::RUNNING);
    }

    /** @brief The command that is performed, also when PC already points to the next one. */
    void the_address_of_the_command()
    {
        Walker walker(program_with("JMP 105"));
        CHECK(walker.place().state.commandAddress == -1);
        for (int address = 100; address <= 103; ++address)
            CHECK(walker.forward(StepSize::COMMAND).state.commandAddress == address);
        CHECK(walker.forward(StepSize::TICK).state.commandAddress == 105);
        CHECK(walker.back(StepSize::TICK).state.commandAddress == 103);
        CHECK(walker.back(StepSize::COMMAND).state.commandAddress == 102);
    }

    AssemblerLine cell(int address, const std::string& text)
    {
        const CompiledCell compiled = Compiler::getCompiledCell(text);
        CHECK(compiled.error.empty());
        return { address, compiled.content };
    }

    /** @brief After every movement a cell is changed; then everything is cancelled one by one. */
    void changes_by_hand_belong_to_the_history()
    {
        for (const char* command : { "ADD 0 200", "STA 0 200", "SHL", "JMP 105", "HLT" })
        {
            Walker walker(program_with(command));
            for (int i = 0; i < 3; ++i)
                walker.forward(StepSize::COMMAND);

            std::vector<Place> places = { walker.place() };
            for (int i = 1; places.back().state.status != RunStatus::FINISHED && i < 100; ++i)
            {
                places.push_back(walker.write({ cell(200, std::to_string(i)) }));
                CHECK(value_of(places.back().state, "MemoryCell_200") == std::to_string(i));
                CHECK(places.back().state.tickCount == places[places.size() - 2].state.tickCount);
                places.push_back(walker.forward(StepSize::MOVEMENT));
            }
            // The end may come without a movement. Then a step back cancels what was before it.
            if (places.back().screen.last_target.empty())
                places.erase(places.end() - 2);
            places.push_back(walker.write({ cell(200, "-1"), cell(201, "HLT") }));
            places.push_back(walker.write({ cell(200, "") }));
            CHECK(places.back().state.status == RunStatus::FINISHED);

            bool same = true;
            for (std::size_t i = places.size() - 1; i-- > 0; )
                same = same && walker.back(StepSize::MOVEMENT) == places[i];
            CHECK(same);
            if (!same)
                std::cout << "  " << command << '\n';
        }
    }

    /** @brief The next movement uses the new value, although it was already prepared with the old one. */
    void a_change_in_the_middle_of_a_tick()
    {
        Walker walker(program_with("SHL"));
        walker.forward(StepSize::COMMAND);
        for (int i = 0; i < 5; ++i)
            walker.forward(StepSize::TICK);              // the fetch and t0 of LDA 0 90
        walker.forward(StepSize::MOVEMENT);
        const Place before = walker.forward(StepSize::MOVEMENT);
        const Place changed = walker.write({ cell(90, "77") });
        CHECK(changed.state.tickCount == before.state.tickCount && changed.state.time == before.state.time);

        const Place after = walker.forward(StepSize::MOVEMENT);
        CHECK(value_of(after.state, "Memory Bus Data") == "77");
        CHECK(after.screen.log.back().second.find("77") != std::string::npos);
        CHECK(walker.back(StepSize::MOVEMENT) == changed);
        CHECK(walker.back(StepSize::MOVEMENT) == before);
    }

    /** @brief A change stays if one goes back only to the place where it was made. */
    void a_change_survives_steps_back()
    {
        Walker walker(program_with("SHL"));
        walker.forward(StepSize::COMMAND);
        const Place changed = walker.write({ cell(90, "8") });
        walker.forward(StepSize::COMMAND);
        CHECK(walker.back(StepSize::COMMAND) == changed);
        walker.forward(StepSize::TICK);
        CHECK(walker.back(StepSize::TICK) == changed);
        CHECK(value_of(walker.back(StepSize::COMMAND).state, "MemoryCell_90") == "5");
    }

    void a_change_while_a_tick_only_waits()
    {
        Walker walker(program_with("SHL"));
        walker.forward(StepSize::COMMAND);
        walker.remote.send<SetDelayCommand>(endless);
        walker.remote.send<RunCommand>();                // t0 at once, then t1 waits
        CHECK(walker.remote.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));
        walker.remote.send<PauseCommand>();
        const Place paused = walker.place();
        const Place changed = walker.write({ cell(101, "LDA 0 91") });
        CHECK(changed.state.tickCount == 9 && changed.state.status == RunStatus::PAUSED);
        CHECK(value_of(changed.state, "MemoryCell_101") == "LDA 0 91");
        walker.remote.send<SetDelayCommand>(0ms);
        CHECK(value_of(walker.forward(StepSize::COMMAND).state, "Register A") == "-3");
        walker.back(StepSize::COMMAND);
        CHECK(value_of(walker.place().state, "MemoryCell_101") == "LDA 0 90");
        CHECK(paused.state.tickCount == 9);
    }

    void a_change_before_the_start_and_during_a_run()
    {
        Walker walker(program_with("SHL"));
        const Place ready = walker.write({ cell(90, "8") });
        CHECK(ready.state.status == RunStatus::READY);
        CHECK(value_of(walker.forward(StepSize::COMMAND).state, "MemoryCell_90") == "8");
        CHECK(value_of(walker.back(StepSize::COMMAND).state, "MemoryCell_90") == "8");

        // nothing changes: no event at all
        walker.write({ cell(90, "8"), cell(300, "") });
        CHECK(only<ChangedByHand>(walker.remote.events).empty());

        walker.remote.send<SetDelayCommand>(endless);
        walker.remote.send<RunCommand>();
        CHECK(value_of(walker.write({ cell(90, "9") }).state, "MemoryCell_90") == "8");
    }

    void clearing_many_cells()
    {
        Walker walker(program_with("SHL"));
        const Place before = walker.forward(StepSize::COMMAND);
        std::vector<AssemblerLine> cells;
        for (int address = 101; address < MEMORY_SIZE; ++address)
            cells.push_back({ address, Word() });
        const Place cleared = walker.write(cells);
        CHECK(value_of(cleared.state, "MemoryCell_256") == "(empty)");
        CHECK(cleared.screen.log.back().second == "6 cells are cleared by hand");
        CHECK(walker.forward(StepSize::COMMAND).state.status == RunStatus::FINISHED);
        CHECK(walker.back(StepSize::COMMAND) == cleared);
        CHECK(walker.back(StepSize::MOVEMENT) == before);
    }

    /** @brief A port and an interrupt between all the movements, and everything is cancelled one by one. */
    void ports_and_interrupts_belong_to_the_history()
    {
        Walker walker("100\n5\n5 200\n100 IN 1\n101 OUT 2\n102 HLT\n200 IRET");
        std::vector<Place> places = { walker.forward(StepSize::MOVEMENT) };
        for (int i = 1; places.back().state.status != RunStatus::FINISHED && i < 200; ++i)
        {
            places.push_back(walker.input(PortInput{ 1, i }));
            CHECK(value_of(places.back().state, "Port 1") == std::to_string(i));
            if (i == 3)
                places.push_back(walker.input(InterruptInput{ 5, true }));
            places.push_back(walker.forward(StepSize::MOVEMENT));
        }
        CHECK(places.back().state.status == RunStatus::FINISHED);
        CHECK(value_of(places.back().state, "Register ICODE") == "5");   // the interrupt was performed
        if (places.back().screen.last_target.empty())
            places.erase(places.end() - 2);

        bool same = true;
        for (std::size_t i = places.size() - 1; i-- > 0; )
            same = same && walker.back(StepSize::MOVEMENT) == places[i];
        CHECK(same);
        CHECK(value_of(walker.place().state, "Port 1") == "0");
    }

    void a_port_and_an_interrupt()
    {
        Walker walker(program_with("SHL"));
        const auto text_of = [&walker](const HandInput& input) {
            walker.remote.events.clear();
            walker.remote.send<ChangeByHandCommand>(input);
            walker.remote.state();
            const auto changes = only<ChangedByHand>(walker.remote.events);
            return changes.empty() ? std::string() : changes[0].text;
        };
        CHECK(text_of(PortInput{ 3, 255 }) == "Port 3 is changed by hand: 255");
        CHECK(value_of(walker.remote.state(), "Port 3") == "255");
        CHECK(text_of(InterruptInput{ 7, true }) == "Interrupt 7 is set by hand");
        CHECK(value_of(walker.remote.state(), "Register INT") == std::string(7, '0') + "1" + std::string(248, '0'));
        CHECK(text_of(InterruptInput{ 7, false }) == "Interrupt 7 is cancelled by hand");
        CHECK(value_of(walker.remote.state(), "Register INT") == std::string(256, '0'));

        // wrong ones and those that change nothing are ignored
        for (const HandInput& input : std::vector<HandInput>{ PortInput{ 4, 1 }, PortInput{ -1, 1 }, PortInput{ 0, 256 },
                PortInput{ 0, -1 }, PortInput{ 3, 255 }, InterruptInput{ 256, true }, InterruptInput{ -1, true }, InterruptInput{ 7, false } })
            CHECK(text_of(input).empty());

        walker.forward(StepSize::COMMAND);
        CHECK(value_of(walker.back(StepSize::COMMAND).state, "Port 3") == "255");   // it was before the start
    }

    /** @brief They come while the program runs, and the run goes on. */
    void ports_and_interrupts_during_a_run()
    {
        Walker walker("100\n4\n5 200\n100 IN 1\n101 JMP 100\n200 IRET");
        walker.forward(StepSize::COMMAND);
        walker.remote.send<SetDelayCommand>(endless);
        walker.remote.events.clear();
        walker.remote.send<RunCommand>();
        CHECK(walker.remote.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));
        walker.screen.show(walker.remote.events);
        const Place before = walker.place();
        Place place = walker.input(PortInput{ 1, 9 });
        CHECK(place.state.status == RunStatus::RUNNING && value_of(place.state, "Port 1") == "9");
        CHECK(place.state.tickCount == before.state.tickCount && place.screen.tick == before.screen.tick);
        place = walker.input(InterruptInput{ 5, true });
        CHECK(place.state.status == RunStatus::RUNNING);

        walker.remote.send<PauseCommand>();
        CHECK(walker.back(StepSize::MOVEMENT).state.status == RunStatus::PAUSED);
        CHECK(value_of(walker.place().state, "Register INT") == std::string(256, '0'));
        CHECK(value_of(walker.back(StepSize::MOVEMENT).state, "Port 1") == "0");

        // at full speed, a program that never ends. The queue is short, so that it is read quickly.
        Remote fast("100\n4\n5 200\n100 IN 1\n101 JMP 100\n200 IRET", 1000);
        fast.send<RunCommand>();
        for (int i = 1; i <= 50; ++i)
        {
            fast.send<ChangeByHandCommand>(PortInput{ 1, i });
            fast.send<ChangeByHandCommand>(InterruptInput{ 5, true });
        }
        const auto end = std::chrono::steady_clock::now() + patience;
        StateEvent state;
        do
        {
            fast.events.clear();
            state = fast.state();
        } while ((value_of(state, "Register A") != "50" || value_of(state, "Register ICODE") != "5") && std::chrono::steady_clock::now() < end);
        CHECK(state.status == RunStatus::RUNNING);
        CHECK(value_of(state, "Port 1") == "50" && value_of(state, "Register A") == "50" && value_of(state, "Register ICODE") == "5");
    }

    /** @brief A step that is going on still ends where it should. */
    void an_input_during_a_step()
    {
        for (StepSize size : { StepSize::TICK, StepSize::COMMAND })
            for (int before = 0; before < 8; ++before)
            {
                Walker model(program_with("SHL"));
                Walker walker(program_with("SHL"));
                for (Walker* each : { &model, &walker })
                {
                    each->forward(StepSize::COMMAND);
                    for (int i = 0; i < before; ++i)
                        each->forward(StepSize::TICK);
                }
                const Place expected = model.forward(size);

                walker.remote.send<SetDelayCommand>(20ms);
                walker.remote.send<ForwardCommand>(size);
                walker.remote.send<ChangeByHandCommand>(PortInput{ 2, 77 });
                walker.remote.send<ChangeByHandCommand>(PortInput{ 3, 78 });
                StateEvent state;
                do
                    state = walker.remote.state();
                while (state.status == RunStatus::RUNNING);
                CHECK(state.tickCount == expected.state.tickCount && state.time == expected.state.time);
                CHECK(value_of(state, "Port 2") == "77" && value_of(state, "Port 3") == "78");
            }
    }

    void run_after_going_back()
    {
        Walker walker(program_with("STA 0 200"));
        const Place end = walker.walk(StepSize::COMMAND).back();
        for (int i = 0; i < 30; ++i)
            walker.remote.send<BackCommand>(i % 2 ? StepSize::MOVEMENT : StepSize::TICK);
        walker.place();
        walker.remote.events.clear();
        walker.remote.send<RunCommand>();
        CHECK(walker.remote.wait_for(RunStatus::FINISHED));
        walker.screen.show(walker.remote.events);
        CHECK(walker.place() == end);
    }

    void only_the_last_ticks_are_kept()
    {
        Walker walker("100\n1\n100 JMP 100", 6);
        for (int i = 0; i < 20; ++i)
            walker.forward(StepSize::TICK);
        for (std::uint64_t tick = 19; tick >= 15; --tick)
            CHECK(walker.back(StepSize::TICK).state.tickCount == tick);

        const Place oldest = walker.place();
        CHECK(walker.back(StepSize::TICK) == oldest);
        CHECK(only<HistoryEnded>(walker.remote.events).size() == 1);
        walker.back(StepSize::COMMAND);
        CHECK(only<HistoryEnded>(walker.remote.events).size() == 1);
        CHECK(walker.forward(StepSize::TICK).state.tickCount == 16);
    }

} // namespace

void test_history()
{
    a_memento_restores_everything();
    a_cell_changed_twice();
    every_movement_of_every_command();
    for (StepSize size : { StepSize::MOVEMENT, StepSize::TICK, StepSize::COMMAND })
        to_the_beginning(size);
    a_program_that_ends_without_hlt();
    an_error_can_be_cancelled();
    from_the_middle();
    a_pause_between_ticks();
    not_while_it_runs();
    the_address_of_the_command();
    changes_by_hand_belong_to_the_history();
    a_change_in_the_middle_of_a_tick();
    a_change_survives_steps_back();
    a_change_while_a_tick_only_waits();
    a_change_before_the_start_and_during_a_run();
    clearing_many_cells();
    ports_and_interrupts_belong_to_the_history();
    a_port_and_an_interrupt();
    ports_and_interrupts_during_a_run();
    an_input_during_a_step();
    run_after_going_back();
    only_the_last_ticks_are_kept();
}
