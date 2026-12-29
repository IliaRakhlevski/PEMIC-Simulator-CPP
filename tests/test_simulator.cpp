/**
 * @file test_simulator.cpp
 * @brief The computer in its own thread, controlled only through the channel.
 */

#include "check.hpp"
#include "remote.hpp"
#include "run.hpp"
#include "tests.hpp"

#include "../Simulator/Simulator.h"

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace {

    const char* const sum = "100\n6\n98 2000\n99 1000\n100 LDA 0 98\n101 ADD 0 99\n102 STA 0 97\n103 HLT";
    const char* const loop = "100\n1\n100 JMP 100";

    using Names = std::vector<std::string>;

    /** @brief Puts a machine after its preparation: PC, E and F are set. */
    void pass_preparation(Remote& remote)
    {
        for (const char* name : { "Register PC", "Flag E", "Flag F" })
            CHECK(targets(remote.forward(StepSize::MOVEMENT)) == Names{ name });
    }

    void loading_sends_the_whole_state()
    {
        Remote remote(sum);
        CHECK(remote.wait_for(RunStatus::READY));
        CHECK(remote.wait([](const Event& event) { return std::holds_alternative<StateEvent>(event); }));

        const StateEvent state = std::get<StateEvent>(remote.events.back());
        CHECK(state.status == RunStatus::READY);
        CHECK(value_of(state, "MemoryCell_100") == "LDA 0 98");
        CHECK(value_of(state, "MemoryCell_98") == "2000");
        CHECK(value_of(state, "MemoryCell_97") == "(empty)");
        CHECK(value_of(state, "Register A") == "0");
        CHECK(only<MovementEvent>(remote.events).empty());   // loading is not a movement
    }

    void run_gives_the_same_as_without_a_thread()
    {
        Remote remote(sum);
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));

        Names texts;
        for (const TextEvent& event : only<TextEvent>(remote.events))
            texts.push_back(event.text);
        CHECK(texts == Run(sum).steps);

        const StateEvent state = remote.state();
        CHECK(value_of(state, "MemoryCell_97") == "3000");
        CHECK(state.status == RunStatus::FINISHED);
        CHECK(state.tickCount == 8 + 8 + 8 + 5);

        // a finished program does not start again by itself
        remote.events.clear();
        remote.send<RunCommand>();
        remote.send<ForwardCommand>(StepSize::TICK);
        remote.state();
        CHECK(remote.events.size() == 1);
    }

    void one_movement_at_a_time()
    {
        Remote remote(sum);
        pass_preparation(remote);

        const Names lda = { "Register MAR",                                                              // fetch
            "Memory Bus Add", "Memory Bus RW", "Memory Bus Data", "Register MBR", "Register PC",
            "Register IR", "Flag E", "Flag F",
            "Register MAR", "Memory Bus Add", "Memory Bus RW", "Memory Bus Data", "Register MBR",        // execute
            "Register A", "Flag E", "Flag F" };
        for (const std::string& name : lda)
            CHECK(targets(remote.forward(StepSize::MOVEMENT)) == Names{ name });

        const StateEvent state = remote.state();
        CHECK(state.tickCount == 8);
        CHECK(value_of(state, "Register A") == "2000");
    }

    void a_movement_tells_where_from_and_what()
    {
        Remote remote(sum);
        pass_preparation(remote);
        const auto movement = only<MovementEvent>(remote.forward(StepSize::MOVEMENT));
        CHECK(movement.size() == 1 && movement[0].from == Names{ "Register PC" });
        CHECK(movement.size() == 1 && movement[0].to.name == "Register MAR" && movement[0].to.value == "100");
        CHECK(movement.size() == 1 && movement[0].to.bits == "000000001100100");
    }

    void the_computer_waits_in_the_middle_of_a_tick()
    {
        Remote remote(sum);
        pass_preparation(remote);
        remote.forward(StepSize::MOVEMENT);              // t0
        remote.forward(StepSize::MOVEMENT);              // t1: MAR to the address bus

        const StateEvent state = remote.state();
        CHECK(state.time == 1);
        CHECK(value_of(state, "Memory Bus Add") == "100");
        CHECK(value_of(state, "Memory Bus RW") == "0");  // the next one, not done yet

        const auto rest = remote.forward(StepSize::TICK);
        CHECK(targets(rest).size() == 4);                // what is left of t1
        CHECK(remote.state().time == 2);
    }

    void one_tick_at_a_time()
    {
        Remote remote(loop);
        pass_preparation(remote);

        const std::vector<int> movements = { 1, 5, 1, 2, 1, 0, 0, 2 };   // fetch and JMP
        for (int i = 0; i < 8; ++i)
        {
            const auto events = remote.forward(StepSize::TICK);
            const auto started = only<TickStarted>(events);
            const auto ended = only<TickEnded>(events);
            CHECK(started.size() == 1 && started[0].number == static_cast<std::uint64_t>(i + 1));
            CHECK(started.size() == 1 && started[0].time == i % 4);
            CHECK(started.size() == 1 && started[0].cycle == (i < 4 ? Cycle::FETCH : Cycle::EXECUTE));
            CHECK(ended.size() == 1 && ended[0].movements == movements[i]);
        }
    }

    void a_movement_passes_over_empty_ticks()
    {
        Remote remote(loop);
        pass_preparation(remote);
        for (int i = 0; i < 5; ++i)
            remote.forward(StepSize::TICK);              // fetch, and t0 of JMP

        const auto events = remote.forward(StepSize::MOVEMENT);
        CHECK(targets(events) == Names{ "Flag E" });     // t3
        CHECK(only<TickStarted>(events).size() == 3);
    }

    void one_command_at_a_time()
    {
        Remote remote(sum);
        for (int command = 1; command <= 3; ++command)
        {
            remote.forward(StepSize::COMMAND);
            const StateEvent state = remote.state();
            CHECK(state.tickCount == static_cast<std::uint64_t>(command) * 8);
            CHECK(state.status == RunStatus::PAUSED);
        }
        remote.forward(StepSize::COMMAND);               // HLT
        CHECK(remote.state().status == RunStatus::FINISHED);
    }

    void pause_works_during_a_delay()
    {
        Remote remote(sum);
        remote.send<SetDelayCommand>(endless);
        remote.send<RunCommand>();
        CHECK(remote.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));

        remote.send<PauseCommand>();
        CHECK(remote.wait_for(RunStatus::PAUSED));
        CHECK(only<MovementEvent>(remote.events).size() == 1);

        // after a pause the first movement does not wait for the old delay
        CHECK(targets(remote.forward(StepSize::MOVEMENT)) == Names{ "Flag E" });
    }

    void impatient_clicks_do_not_delay_the_pause()
    {
        Remote remote(sum);
        remote.send<SetDelayCommand>(endless);
        for (int click = 0; click < 20; ++click)
            remote.send<ForwardCommand>(StepSize::COMMAND);
        remote.send<PauseCommand>();
        CHECK(remote.wait_for(RunStatus::PAUSED));
        remote.state();                                  // and nothing comes after the pause
        CHECK(only<MovementEvent>(remote.events).size() <= 1);
        CHECK(only<StatusEvent>(remote.events).back().status == RunStatus::PAUSED);
    }

    void a_new_delay_works_at_once()
    {
        Remote remote(sum);
        remote.send<SetDelayCommand>(endless);
        remote.send<RunCommand>();
        CHECK(remote.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));

        remote.send<SetDelayCommand>(0ms);
        CHECK(remote.wait_for(RunStatus::FINISHED));
    }

    void the_delay_is_kept()
    {
        Remote remote(sum);
        CHECK(remote.wait_for(RunStatus::READY));
        remote.send<SetDelayCommand>(20ms);
        const auto start = std::chrono::steady_clock::now();
        remote.send<RunCommand>();
        for (int i = 0; i < 6; ++i)
            CHECK(remote.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));
        CHECK(std::chrono::steady_clock::now() - start >= 5 * 20ms);
    }

    void a_new_program_replaces_the_running_one()
    {
        Remote remote(loop);
        remote.send<RunCommand>();
        CHECK(remote.wait([](const Event& event) { return std::holds_alternative<TickEnded>(event); }));

        remote.load(sum);
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));
        CHECK(value_of(remote.state(), "MemoryCell_97") == "3000");
    }

    void the_status_is_never_lost()
    {
        Remote remote(loop, 100);                        // an endless program at full speed
        remote.send<RunCommand>();
        std::this_thread::sleep_for(50ms);
        remote.send<SendStateCommand>();
        std::this_thread::sleep_for(50ms);

        const auto batch = remote.channel.events.takeAll();
        CHECK(batch.lostCount > 0);
        const std::vector<Event> events(batch.values.begin(), batch.values.end());
        const auto statuses = only<StatusEvent>(events);
        CHECK(statuses.size() == 2 && statuses.back().status == RunStatus::RUNNING);
        const auto states = only<StateEvent>(events);    // after loading, and the one we asked for
        CHECK(states.size() == 2 && states.back().status == RunStatus::RUNNING);

        remote.send<PauseCommand>();
        CHECK(remote.wait_for(RunStatus::PAUSED));
        CHECK(remote.state().tickCount == remote.state().tickCount);
    }

    void the_thread_always_ends()
    {
        const auto start = std::chrono::steady_clock::now();
        { Remote idle(sum); }
        {
            Remote running(loop, 100);                   // nobody reads the events
            running.send<RunCommand>();
            std::this_thread::sleep_for(20ms);
        }
        {
            Remote waiting(sum);
            waiting.send<SetDelayCommand>(endless);
            waiting.send<RunCommand>();
            CHECK(waiting.wait([](const Event& event) { return std::holds_alternative<MovementEvent>(event); }));
        }
        {
            Remote paused(sum);
            pass_preparation(paused);
            paused.forward(StepSize::MOVEMENT);
            paused.forward(StepSize::MOVEMENT);          // in the middle of t1
        }
        CHECK(std::chrono::steady_clock::now() - start < patience);
    }

    void the_state_helps_after_lost_events()
    {
        Remote remote(sum, 5);                           // almost no room
        remote.send<RunCommand>();
        std::this_thread::sleep_for(200ms);              // this side "hangs"
        remote.simulator.reset();                        // executes what is left, then ends

        const auto batch = remote.channel.events.takeAll();
        CHECK(batch.lostCount > 0);
        CHECK(batch.values.size() >= 5);                 // the status and the state are always there

        Remote again(sum, 5);
        again.send<RunCommand>();
        again.wait_for(RunStatus::FINISHED);
        CHECK(value_of(again.state(), "MemoryCell_97") == "3000");
    }

    void a_mistake_in_a_program_ends_only_the_run()
    {
        Remote remote("100\n1\n100 LDA 0 98");           // the cell is empty
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));
        bool told = false;
        for (const TextEvent& event : only<TextEvent>(remote.events))
            told = told || event.text.find("ERROR") != std::string::npos;
        CHECK(told);

        // a program that cannot even be loaded
        CompiledProgram wrong;
        wrong.lines.push_back({ 40000, Word::fromNumber(1) });
        remote.send<LoadCommand>(std::move(wrong));
        CHECK(remote.wait_for(RunStatus::EMPTY));

        remote.load(sum);
        remote.send<RunCommand>();
        CHECK(remote.wait_for(RunStatus::FINISHED));
    }

    /** @brief The next question comes right after the answer, and the program still ends. */
    void endless_questions_do_not_stop_the_run()
    {
        Remote remote("100\n3\n100 IN 1\n101 OUT 2\n102 HLT");
        remote.send<RunCommand>();
        const auto end = std::chrono::steady_clock::now() + patience;
        StateEvent state;
        do
        {
            remote.events.clear();
            state = remote.state();
        } while (state.status != RunStatus::FINISHED && std::chrono::steady_clock::now() < end);
        CHECK(state.status == RunStatus::FINISHED);
    }

    void two_computers_do_not_disturb_each_other()
    {
        Remote first(sum);
        Remote second("100\n4\n98 7\n100 LDA 0 98\n101 STA 0 97\n102 HLT");
        first.send<RunCommand>();
        second.send<RunCommand>();
        CHECK(first.wait_for(RunStatus::FINISHED));
        CHECK(second.wait_for(RunStatus::FINISHED));
        CHECK(value_of(first.state(), "MemoryCell_97") == "3000");
        CHECK(value_of(second.state(), "MemoryCell_97") == "7");
    }

} // namespace

void test_simulator()
{
    loading_sends_the_whole_state();
    run_gives_the_same_as_without_a_thread();
    one_movement_at_a_time();
    a_movement_tells_where_from_and_what();
    the_computer_waits_in_the_middle_of_a_tick();
    one_tick_at_a_time();
    a_movement_passes_over_empty_ticks();
    one_command_at_a_time();
    pause_works_during_a_delay();
    impatient_clicks_do_not_delay_the_pause();
    a_new_delay_works_at_once();
    the_delay_is_kept();
    a_new_program_replaces_the_running_one();
    the_status_is_never_lost();
    the_thread_always_ends();
    the_state_helps_after_lost_events();
    a_mistake_in_a_program_ends_only_the_run();
    endless_questions_do_not_stop_the_run();
    two_computers_do_not_disturb_each_other();
}
