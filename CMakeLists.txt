cmake_minimum_required(VERSION 3.15)
project(pemic_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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

# --- the simulator core ---
add_library(pemic_core STATIC
    "ALU Operations/Data.cpp"
    "ALU Operations/DataOperation.cpp"
    "Assembler Program/AssemblerLine.cpp"
    "Assembler Program/Compiler.cpp"
    "Assembler Program/InstructionTable.cpp"
    "Assembler Program/PerformAssemblerCommand.cpp"
    "Assembler Program/ProgramRunning.cpp"
    "Assembler Program/StringUtils.cpp"
    "Computer Logic Elements/Computer.cpp"
    "Computer Logic Elements/ComputerLogicBuffer.cpp"
    "Computer Logic Elements/ComputerLogicElement.cpp"
    "Computer Logic Elements/ComputerLogicElementType.cpp"
    "Computer Logic Elements/ComputerLogicINTReg.cpp"
    "Computer Logic Elements/ComputerLogicMemory.cpp"
    "Computer Logic Elements/ControlUnit.cpp"
    "Computer Logic Elements/Word.cpp"
    Log.cpp
    Utils.cpp
)

# --- the console program ---
add_executable(pemic_simulator Source.cpp)
target_link_libraries(pemic_simulator PRIVATE pemic_core)

# --- tests ---
enable_testing()
add_executable(pemic_tests
    tests/main.cpp
    tests/test_reference.cpp
    tests/test_errors.cpp
    tests/test_running.cpp
    tests/test_word.cpp
)
target_link_libraries(pemic_tests PRIVATE pemic_core)
add_test(NAME pemic_tests
    COMMAND pemic_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/reference")
