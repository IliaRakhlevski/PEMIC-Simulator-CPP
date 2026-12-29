#pragma once
/**
 * @file remote.hpp
 * @brief The other side of a channel, for the tests of the simulator.
 */

#include "check.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Simulator/Simulator.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace std::chrono_literals;
using Milliseconds = std::chrono::milliseconds;

/** @brief Long enough for any computer; reached only if a test fails. */
inline constexpr auto patience = 10s;

/** @brief A delay that no test could sit out. */
inline constexpr Milliseconds endless = 10min;

/** @brief The other side of the channel: gives commands and reads events. */
class Remote
{
public:
    Computer computer;
    Channel channel;
    std::optional<Simulator> simulator;
    std::vector<Event> events;   ///< Everything that has come so far.

    explicit Remote(const char* text, std::size_t limit = 1000000, std::size_t history = History::DEFAULT_LIMIT)
        : channel(limit)
    {
        simulator.emplace(computer, channel, history);
        load(text);
    }

    template <typename T, typename... Arguments>
    void send(Arguments&&... arguments)
    {
        channel.commands.push(std::make_unique<T>(std::forward<Arguments>(arguments)...));
    }

    void load(const char* text)
    {
        CompiledProgram compiled = Compiler::getCompiledProgram(text);
        CHECK(compiled.errors.empty());
        send<LoadCommand>(std::move(compiled));
    }

    /** @brief Reads events until the given status. False if it does not come. */
    bool wait_for(RunStatus status)
    {
        return wait([status](const Event& event) {
            const auto* change = std::get_if<StatusEvent>(&event);
            return change && change->status == status;
        });
    }

    template <typename Condition>
    bool wait(Condition condition)
    {
        const auto end = std::chrono::steady_clock::now() + patience;
        while (std::chrono::steady_clock::now() < end)
            if (auto event = channel.events.waitPopFor(100ms))
            {
                events.push_back(std::move(*event));
                if (condition(events.back()))
                    return true;
            }
        return false;
    }

    /** @brief One step forward: what it reported before the pause. */
    std::vector<Event> forward(StepSize size)
    {
        events.clear();
        send<ForwardCommand>(size);
        CHECK(wait([](const Event& event) {
            const auto* change = std::get_if<StatusEvent>(&event);
            return change && change->status != RunStatus::READY && change->status != RunStatus::RUNNING;
        }));
        return events;
    }

    /** @brief All the values, asked for now. */
    StateEvent state()
    {
        send<SendStateCommand>();
        CHECK(wait([](const Event& event) { return std::holds_alternative<StateEvent>(event); }));
        const auto* found = events.empty() ? nullptr : std::get_if<StateEvent>(&events.back());
        return found ? *found : StateEvent{};
    }
};

template <typename T>
std::vector<T> only(const std::vector<Event>& events)
{
    std::vector<T> result;
    for (const Event& event : events)
        if (const T* found = std::get_if<T>(&event))
            result.push_back(*found);
    return result;
}

inline std::string value_of(const StateEvent& state, const std::string& name)
{
    for (const ElementValue& element : state.values)
        if (element.name == name)
            return element.value;
    return "(empty)";
}

/** @brief The names of the elements that received a value. */
inline std::vector<std::string> targets(const std::vector<Event>& events)
{
    std::vector<std::string> result;
    for (const MovementEvent& movement : only<MovementEvent>(events))
        result.push_back(movement.to.name);
    return result;
}
