cmake_minimum_required(VERSION 3.15)
project(pemic_simulator VERSION 1.0 LANGUAGES CXX)
if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- the window, needs Qt 6: enable with -DPEMIC_GUI=ON ---
option(PEMIC_GUI "Build the window (needs Qt 6)" OFF)
if(PEMIC_GUI)
    # one .exe without DLLs: Qt and the C++ runtime are linked in
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(MSVC)
    add_compile_options(/W3 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# --- sanitizers: enable with -DPEMIC_SANITIZE=ON ---
option(PEMIC_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(PEMIC_SANITIZE AND NOT MSVC)
    # stop on the first error, so that the test fails
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

option(PEMIC_THREAD_SANITIZE "Build with ThreadSanitizer" OFF)   # cannot be used together with the others
if(PEMIC_THREAD_SANITIZE AND NOT MSVC)
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
endif()

find_package(Threads REQUIRED)

# --- the simulator core ---
add_library(pemic_core STATIC
    "ALU Operations/Data.cpp"
    "ALU Operations/DataOperation.cpp"
    "Assembler Program/Compiler.cpp"
    "Assembler Program/InstructionTable.cpp"
    "Assembler Program/PerformAssemblerCommand.cpp"
    "Assembler Program/ProgramRunning.cpp"
    "Assembler Program/RunState.cpp"
    "Assembler Program/StringUtils.cpp"
    "Computer Logic Elements/Computer.cpp"
    "Computer Logic Elements/ComputerLogicBuffer.cpp"
    "Computer Logic Elements/ComputerLogicElement.cpp"
    "Computer Logic Elements/ComputerLogicINTReg.cpp"
    "Computer Logic Elements/ComputerLogicMemory.cpp"
    "Computer Logic Elements/ControlUnit.cpp"
    "Computer Logic Elements/Word.cpp"
    "Simulator/History.cpp"
    "Simulator/Origin.cpp"
    "Simulator/Origins.cpp"
    "Simulator/Simulator.cpp"
)
target_link_libraries(pemic_core PUBLIC Threads::Threads)

# --- the console program ---
add_executable(pemic_simulator Source.cpp)
target_link_libraries(pemic_simulator PRIVATE pemic_core)
if(WIN32)
    target_sources(pemic_simulator PRIVATE app/icons/icon.rc)
endif()

# --- tests ---
enable_testing()
add_executable(pemic_tests
    tests/main.cpp
    tests/test_reference.cpp
    tests/test_commands.cpp
    tests/test_errors.cpp
    tests/test_help.cpp
    tests/test_history.cpp
    tests/test_origin.cpp
    tests/test_queue.cpp
    tests/test_running.cpp
    tests/test_simulator.cpp
    tests/test_ticks.cpp
    tests/test_word.cpp
)
target_link_libraries(pemic_tests PRIVATE pemic_core)
add_test(NAME pemic_tests
    COMMAND pemic_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference")

if(PEMIC_GUI)
    add_subdirectory(app/gui)
endif()
