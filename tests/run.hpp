#pragma once
/**
 * @file run.hpp
 * @brief Compiles and runs one program, and keeps everything it reported.
 */

#include "check.hpp"

#include "../Assembler Program/Compiler.h"
#include "../Assembler Program/ProgramRunning.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

/** @brief A computer that has run one program. */
class Run : private ISimulatorObserver
{
public:
    Computer computer;
    std::vector<std::string> steps;

    /** @param prepare Called after the program has been loaded: sets ports, flags and so on. */
    explicit Run(const char* text, const std::function<void(Computer&)>& prepare = [](Computer&) {})
    {
        CompiledProgram compiled = Compiler::getCompiledProgram(text);
        CHECK(compiled.errors.empty());

        ProgramRunning running(computer, std::move(compiled));
        running.addObserver(*this);
        running.loadProgToMemory();
        prepare(computer);
        running.run();
    }

    /** @param interrupt The interrupt raised before the start. */
    Run(const char* text, int interrupt)
        : Run(text, [interrupt](Computer& prepared) { prepared.m_RegINT.setValue(interrupt, true); }) {}

    bool reported(const std::string& text) const
    {
        return std::any_of(steps.begin(), steps.end(),
            [&](const std::string& step) { return step.find(text) != std::string::npos; });
    }

    /** @brief The value of a memory cell as text. */
    std::string cell(int address) const { return computer.m_Memory.getCell(address).getValueText(); }

private:
    void onStep(const std::string& text) override { steps.push_back(text); }
};
