# PEMIC Interactive Computer Simulator (C++17)

[![CI](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/actions/workflows/ci.yml/badge.svg)](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/actions/workflows/ci.yml)

A simulator of **PEMIC** (Pedagogical Model of Instruction Computer), a teaching model of a
von Neumann computer. It compiles a program written in PEMIC assembly language, loads it into the
simulated memory and executes it tick by tick, as the clock of a real machine would. In the window you see every
value move between the registers, the buses, the memory and the ALU, forward **and back**.

**[Download for Windows](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/releases/latest)** · [Get started](#get-started)

![The window: the assembly editor, the buttons, the computer with a value moving from the ALU to register A, the log, and Help that explains why register A holds 3000](docs/images/window.png)

### Demo

One take, under 2 minutes, no sound. An example is opened from Help with one click and gets a typing mistake; the compiler marks
the line, and it is corrected. Then the program goes tick by tick until 3000 comes to register A, Help says why it is
there, three ticks are undone and done again, the values are shown as bits, and the program runs to the end.

▶ **[Watch the demo video](docs/media/PEMIC-Interactive-demo.mp4)**

### What is special

- **Go back in time.** A command, a tick or a single movement can be undone, and the whole computer returns with it.
- **Ask any part why.** Right-click a register, a flag, a bus or a memory cell: Help says what it is, what it holds
  now, where that value came from and when.
- **Look at the bits.** One switch shows all the values as bits, and a command and a number look the same.
- **Interfere.** Change a memory cell, a port or an interrupt by hand and see what the program does.

The simulator core is standard C++17 and uses no operating system API and no third-party library.
The window uses Qt 6.

**Source of the model.** PEMIC is not my design. The machine, its instruction set and its assembly
language are described in the textbook by Dr. Arie Pikaz, *Computer Organization and Programming*
(ארגון המחשב ותכנותו, in Hebrew), The Open University of Israel, 1999: volume 1, chapter 3, pages 75–179.

> **Version 1.0.** All 20 instructions and the window work. See [Current state](#current-state).

---

## Get started

### Install

1. Open the [latest release](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/releases/latest) and download the zip whose name
   begins with `PEMIC-Interactive`. ("Source code" there is the code, without the program.)
2. Unzip it and run `PEMIC Interactive Computer Simulator.exe`. Nothing else has to be installed.

It needs 64-bit Windows 10 or 11 and was checked on Windows 11. The program has no digital signature, so Windows may
show "Windows protected your PC": press **More info**, then **Run anyway**.

There is no ready program for Linux and macOS. The core and the tests are built on Linux at every push, the window was
never built there. To build the program yourself, see [Building](#building).

### Run the first program

1. Press F1. At the end of the contents choose "Add two numbers" and press "Open in the editor". The program is already in
   the memory.
2. Press Forward next to Tick a few times and watch the numbers travel over the buses. Back undoes a tick.
3. Right-click register A and choose "What is A?": Help says what it is and why it holds this value.
4. Press Run. The program goes to its end, and cell 100 holds the result, 3000.

### Change it

    101            address of the first instruction
    5              number of lines that follow
    98  2000       a number in cell 98
    99  1000       a number in cell 99
    101 LDA 98     take the number from cell 98 to register A
    102 ADD 99     add the number from cell 99
    103 STA 100    put the result into cell 100

Write 7 instead of 2000, press Compile and then Run: now cell 100 holds 1007. If there is a mistake in the program,
Compile marks the line and says what is wrong. All 20 instructions are in Help, and the format is in
[Program format](#program-format).

---

## The window

| | |
|---|---|
| Run, Pause | the whole program, with a stop at any moment |
| Command, Tick, Movement | one step of this size, forward or back |
| Delay, Fast Run | the time between two movements, or no delay at all |
| Text / Bits | how the values are shown |
| Compile | checks the program in the editor and loads it into the memory |
| New Run | loads the same program again |
| Save Report | saves the log of the run to a file |

In every movement the source is blue and the destination is red. The line under the computer says the same in words, and
the log keeps all of them with their ticks.

**By hand.** Double-click a memory cell while nothing runs, or a port at any time. Click a row of INT to raise an
interrupt or to cancel it. The registers are changed only by the computer itself.

**Help** (F1) is inside the program: the idea of the machine, every register and part, all 20 instructions and seven
examples that open in the editor with one click. When a part of the computer is chosen, two boxes above the page follow
the run. In the picture they say:

    Register A now: 3000
    Why 3000 in register A?
    It came from Result in the ALU.
    When: ADD 0 99 from cell 102 was performed, tick 15.

---

## Structure of the computer

![The CPU with registers PC, MAR, MBR, IR, X, A, the cycle flags, the result flags and the ALU; three buses connect it to the main memory and three more to the ports of the I/O device](docs/images/structure.svg)

The computer has three parts: the **CPU**, the **main memory** and the **I/O device**. They exchange
information only through buses.

### Registers

| Register | Size | Role |
|---|---|---|
| PC | 15 bits | address of the next instruction |
| MAR | 15 bits | address of the memory cell being accessed |
| MBR | 24 bits, signed | everything read from or written to memory passes through it |
| IR | 24 bits | the instruction being executed |
| A | 24 bits, signed | accumulator: first ALU operand, receives the result |
| X | 15 bits | index register, used to calculate addresses |
| E, F | 1 bit each | current cycle: fetch (E = 0, F = 1) or execute (E = 1, F = 0) |
| S, C, Z, O | 1 bit each | sign, carry, zero and overflow of the last ALU operation |
| M | 1 bit | an interrupt is being served |
| SW | 5 bits | S, C, O, Z and M as bits 0–4; used by `LDSW` and `STSW` |
| INT | 256 bits | interrupt requests |
| ICODE | 8 bits | number of the interrupt being served |

### ALU

The ALU has three 24-bit registers of its own: **ALU A** and **ALU MBR** hold the operands and
**ALU RES** receives the result. It works on arrays of bits in two's complement, as the hardware
would, and does not use the arithmetic of the host computer. After every operation it sets S, C, Z and O.

### Main memory

32768 cells of 24 bits, addresses 0–32767. A cell holds either a number (−8388608 … 8388607) or an
instruction. Program and data share the same memory.

### A word of 24 bits

A number is kept in two's complement. An instruction has three fields; the layout and the opcodes are
those of the book:

| Bits | Field | In `LDA 0 99` |
|---|---|---|
| 16–23 | opcode | `00001010` (0A) |
| 15 | IX, the addressing mode | `0` |
| 0–14 | AD, the address | `000000001100011` (99) |

The same 24 bits read as a number are 655459. A real machine cannot tell the difference: a word is an
instruction when it is fetched and a number when it is an operand. The simulator keeps a mark next to the
bits: number, instruction or empty. It is used to show the word as text and to report errors, never in calculations.

### Buses

| Bus | Size | Direction | Carries |
|---|---|---|---|
| Address | 15 bits | CPU → memory | the cell number, from MAR |
| Read/Write | 1 bit | CPU → memory | 1 = read, 0 = write |
| Data | 24 bits | both | the value or the instruction, to or from MBR |

A second set of three buses leads to the four 8-bit ports of the I/O device. `IN` and `OUT` use it.

---

## How information moves

The CPU repeats two cycles: **fetch** an instruction from memory, then **execute** it. The diagrams
follow this program, which adds two numbers (how the steps are divided into ticks is shown [below](#ticks)):

    101
    5
    98  2000
    99  1000
    101 LDA 98
    102 ADD 99
    103 STA 100

### Fetch

The fetch cycle is the same for every instruction. Here it brings `LDA 98` from address 101:

![Fetch cycle: the address goes from PC to MAR and to the address bus, the instruction returns over the data bus to MBR and IR](docs/images/fetch.svg)

1. PC (101) is copied to MAR.
2. MAR is copied to the address bus.
3. The read/write bus is set to 1 (read).
4. Memory puts the content of cell 101 on the data bus.
5. The data bus is copied to MBR.
6. PC is incremented and now points to the next instruction, 102.
7. MBR is copied to IR.
8. The flags switch to the execute cycle: E = 1, F = 0.

### Execute: reading memory and using the ALU

`ADD 99` adds the number at address 99 to A:

![Execution of ADD 99: the operand travels from memory to MBR and to the ALU, the result returns to A](docs/images/execute-add.svg)

1. The address from IR (99) is copied to MAR.
2. MAR is copied to the address bus.
3. The read/write bus is set to 1 (read).
4. Memory puts 1000 on the data bus.
5. The data bus is copied to MBR.
6. MBR is copied to ALU MBR.
7. A (2000) is copied to ALU A.
8. The ALU adds the operands; ALU RES = 3000.
9. The flags S, C, Z and O are set.
10. ALU RES is copied to A.

At the end the flags return to the fetch cycle: E = 0, F = 1.

The other instructions that read memory use parts of the same path. `LDA` stops at MBR and copies it
to A, `LDX` copies it to X, and `CMP` subtracts and sets the flags but leaves A unchanged. `SHL` shifts
A inside the ALU and does not access memory.

### Execute: writing memory

`STA 100` stores A at address 100:

![Execution of STA 100: A goes to MBR, over the data bus and into memory cell 100](docs/images/execute-sta.svg)

1. The address from IR (100) is copied to MAR.
2. A (3000) is copied to MBR.
3. MAR is copied to the address bus.
4. The read/write bus is set to 0 (write).
5. MBR is copied to the data bus.
6. The data bus is copied to memory cell 100.

### Addressing modes

| Mode | Example | Address in MAR |
|---|---|---|
| Direct | `LDA 98` or `LDA 0 98` | 98 |
| Indexed | `LDA 1 98` | 98 + X |

### Jumps

A jump does not access memory. It writes its own address to PC, so the next fetch continues from there.

| Instruction | Jumps when |
|---|---|
| `JMP` | always |
| `JE` | Z = 1 |
| `JG` | Z = 0 and O = S |
| `JL` | Z = 0 and O ≠ S |

### Ports

`IN 2` copies port 2 over the I/O data bus to MBR and from there to A. `OUT 2` copies the low 8 bits of A
to MBR and over the I/O data bus to port 2. A port holds 0–255.

### Interrupts

After every instruction the CPU looks at INT. If a request waits and M = 0:

1. ICODE receives the lowest number that waits, for example 5.
2. PC is saved in memory cell 256.
3. M is set to 1, so the handler itself is not interrupted, and bit 5 of INT is cleared.
4. PC receives the content of cell 5, the address of the handler.

`IRET` ends the handler: it clears M and copies the low 15 bits of cell 256 back to PC.

### Ticks

Each cycle takes four ticks, t0–t3, so an ordinary instruction takes eight. The counter of the ticks is
called CTR in the book. It has two bits: after 3 comes 0, and the next cycle begins.

| | Fetch (F = 1, E = 0) | Execute (F = 0, E = 1), here `ADD 99` | Interrupt (F = 0, E = 0) |
|---|---|---|---|
| t0 | MAR ← PC | MAR ← IR[AD] | ICODE ← INT, MAR ← 256, MBR ← PC |
| t1 | MBR ← Mem[MAR], PC ← PC + 1 | MBR ← Mem[MAR] | Mem[MAR] ← MBR, M ← 1, clear the bit of INT |
| t2 | IR ← MBR | A ← A + MBR, flags | MAR ← ICODE, MBR ← Mem[MAR] |
| t3 | F ← 0, E ← 1 | E ← 0; F ← 1 unless an interrupt must start | PC ← MBR, F ← 1 |

Some instructions have nothing to do on some ticks: a jump works on t0 and is idle on t1 and t2. `HLT` stops
CTR on t0, and the program ends.

The fetch and execute cycles are divided as in the book. The interrupt cycle is not: in the book cells 0–255 hold
`JMP` instructions and PC receives ICODE itself. Here, as in the C# version, they hold the addresses of the
handlers, so the address is read on t2 and t3.

### Copying to a wider register

`IN`, `OUT`, `STX` and `STSW` copy 8, 15 or 5 bits to a register of 24 bits. The other bits become 0, as in
the C# version.

### The same thing in the log

This is what the simulator prints while executing `ADD 99`:

    Execute ADD command
        Direct addressing mode: Set value IR[AD] = 99 in register 'MAR'
        Copy value 99 from register 'MAR' to memory address bus
        Set '1' (read) to memory read/write bus
        Copy value 1000 from memory to memory data bus
        Copy value 1000 from memory data bus to register 'MBR'
        Copy value 1000 from 'MBR' to register 'ALU MBR' in ALU
        Copy value 2000 from 'A' to register 'ALU A' in ALU
        Performing of 'ADD 0 99' command
        Set value 0 in register 'S'
        Set value 0 in register 'C'
        Set value 0 in register 'Z'
        Set value 0 in register 'O'
        Copy value 3000 from register 'ALU RES' to register 'A'
        Set value 0 in register 'E'
        Set value 1 in register 'F'
    End of command execution

---

## Program format

The first line is the address of the first instruction, the second is the number of lines that
follow. Every other line starts with its memory address and holds a number or an instruction.
The program stops when it reaches a cell that holds no instruction.

---

## Structure of the code

![main passes the program text to the Compiler and creates the computer and the observers; ProgramRunning executes the CompiledProgram through ControlUnit, which works with Computer and DataOperation; steps and changes go through Notifier to ConsoleView and FileLog](docs/images/software.svg)

### Modules

| Directory | Main classes | Responsibility |
|---|---|---|
| `Assembler Program` | `Compiler`, `StringUtils` | check the program text and turn it into words |
| | `CompiledProgram`, `AssemblerLine` | the compiled program: address and content of every line |
| | `InstructionTable` | all instructions: name, opcode, operands; kept in dictionaries |
| | `ProgramRunning` | loads the program into memory and runs it: start, pause, tick, step |
| | `RunState` and 3 derived classes | stopped, running or paused: what start, pause, tick and step do |
| | `PerformAssemblerCommand` and 20 derived classes | what each instruction does on t0, t1 and t2; `get()` finds the object for an opcode |
| `Computer Logic Elements` | `Computer` | owns all parts of the machine |
| | `ControlUnit` | `tick()` performs one tick of a cycle on one computer; contains the shared micro-operations |
| | `ComputerLogicBuffer` | one register, flag, bus, port or memory cell |
| | `ComputerLogicMemory` | the main memory, 32768 buffers |
| | `ComputerLogicINTReg` | the interrupt register |
| | `Word` | 24 bits: a number or an instruction, the content of every element |
| `ALU Operations` | `Data`, `DataOperation` | a number as an array of bits, and the ALU operations on it |
| `Observer` | `ISimulatorObserver` | the interface of everything that listens to the simulator |
| | `Notifier` | the list of observers, one for each computer |
| `Output` | `ConsoleView` | prints every step to the console |
| | `FileLog` | writes every step to `Log.txt` |
| root | `Source.cpp` | `main()`: a sample program, creates the computer and the output |
| `tests` | `test_reference.cpp` | comparison with the C# version |
| | `test_errors.cpp` | mistakes that were fixed and must not come back |
| | `test_commands.cpp` | instructions one by one |
| | `test_ticks.cpp` | every cycle and instruction tick by tick, pause and step |
| | `test_running.cpp` | programs without a log from the C# version, two computers at once |
| | `test_word.cpp` | the 24-bit word and the opcodes |

| | `test_queue.cpp` | the queue between two threads |
| | `test_simulator.cpp` | the simulator in its own thread: commands, events, changes by hand |
| | `test_history.cpp` | steps back of every size |
| | `test_origin.cpp` | the answers to "why does it hold this value?" |
| | `test_help.cpp` | runs the programs from the Help pages |
| `Simulator` | `Simulator` | runs programs on one computer in a thread of its own |
| | `Channel` | two queues between the simulator and the window: commands and events |
| | `Command` and 9 derived classes | what the window asks for: load, run, pause, forward, back… |
| | `History` | the steps of a run, to go back |
| | `Origins` | where the last value of every element came from |
| `Threads` | `ThreadSafeQueue` | passes values from one thread to another |
| `app/gui` | `MainWindow`, `RunController` | the window and its end of the channel |
| | `ComputerView`, `EditorPanel`, `ControlPanel`, `HelpPanel`, `LogView` | the parts of the window |
| `app/help` | | the pages and pictures of Help, built into the program |

### Classes

![Class diagram: AssemblerLine and ComputerLogicBuffer own a Word; InstructionTable gives its text; PerformAssemblerCommand receives it; machine elements tell the Notifier about changes, and it tells the observers](docs/images/classes.svg)

A triangle means inheritance, a diamond means ownership.

- Registers (except INT), buses and memory cells are `ComputerLogicBuffer` objects and hold the same type,
  `Word`. This is why an instruction can travel over the data bus in the same way as a number.
- `Word` is a small value. It is copied like a number, so a register never shares its value with the memory
  cell it came from.
- Every element shows its value in two forms: `getValueText()` gives `-5` or `LDA 0 99`, `getBitsText()` gives
  the bits, as many as the element has.

### From text to result

1. `main()` passes the program text to `Compiler::getCompiledProgram()`. The compiler checks every
   line and turns its content into a `Word`: an instruction with `Word::fromCommand()`, a number with
   `Word::fromNumber()`.
2. `main()` creates a `Computer`, passes it with the compiled program to `ProgramRunning`, adds the
   observers and calls `loadProgToMemory()`. The machine is reset and every line is copied to its memory cell.
3. `run()` writes the start address to PC and calls `tick()` until PC points to a cell
   without an instruction, `HLT` is executed or an error is found.

If the program has errors, `main()` prints `CompiledProgram::errors` and does not start it.

### One instruction in the code

This is what happens during `ADD 99`:

![Call sequence: ProgramRunning looks at the next cell, calls tick four times for the fetch cycle and four times for the execute cycle, which calls t0, t1 and t2 of the ADD class; the shared micro-operations of ControlUnit change the Computer and use DataOperation](docs/images/calls.svg)

`ProgramRunning` does not know which instruction it executes. `ControlUnit` takes the opcode from IR,
finds the object for it and calls the virtual `t0()`, `t1()` or `t2()`: the class of the instruction decides what to do.
t3 is the same for all instructions, so `ControlUnit` performs it itself. The classes are short, because the
micro-operations are functions of `ControlUnit`, which it receives as a parameter: for example `setMAR()`,
`moveDataFromMemToMBR()` and `moveDataFromAluResToA()`. They all use `copyValue()` or `setNumber()`, which
report the step and the transfer and then change the element.

### Run, pause and step

The core knows nothing about real time: the clock is outside and calls `tick()`. In the console it is a loop
without delays, which is what `run()` does:

    pr.start();
    while (pr.isRunning())
      pr.tick();

With the window, `Simulator` calls it and waits between the movements, see [below](#the-window-and-the-simulator). One
clock can serve several computers.

| | Stopped | Running | Paused |
|---|---|---|---|
| `start()` | begins the program | – | continues |
| `pause()` | – | pauses, also in the middle of an instruction | – |
| `tick()` | begins the program, one tick, pauses | one tick | one tick, still paused |
| `step()` | begins the program, one instruction, pauses | to the end of the instruction | to the end of the instruction, still paused |

The interrupt cycle is a step of its own. `getControlUnit()` tells the cycle, the number of the next tick and how many
ticks the program has taken.

### The window and the simulator

![The window and RunController live in one thread, Simulator and Computer in another; between them is the Channel with a queue of commands and a queue of events](docs/images/threads.svg)

The computer works in a thread of its own, so the window never freezes, even at full speed. The two threads share only
the `Channel`:

- the window sends **commands**. Each is an object that the simulator performs when it takes it from the queue;
- the simulator answers with **events**. The window takes them about 60 times a second and never touches the computer.

The queue of events has a limit. At full speed the window cannot show everything, so the oldest text and movements are
forgotten, and the simulator never waits for the window. What must arrive always arrives.

`main()` creates the parts and passes them inside, and none of them knows how the others are created:

    Computer computer;
    Channel channel;
    Simulator simulator(computer, channel);

    RunController controller(channel);
    MainWindow window(controller);

### Going back

Before every tick `ProgramRunning` gives a **memento**, a snapshot of its state and of the computer. The memory is
not copied, only the cells that change are remembered. `History` keeps up to 10000 mementos and does not look inside. To go back, the simulator returns the snapshot. If the goal is
in the middle of a tick, it then repeats the first movements of that tick without delay. Changes made by hand during the
run are remembered and undone too.

### Why does it hold this value?

With every movement `Origins` remembers for the destination where the value came from, during which instruction and
on which tick. A step back restores these records as well, so the answer always fits what is on the screen.

### Notifications

The core does not print anything. It reports what happens to observers, which are created outside and
passed to it (dependency injection):

    ConsoleView view;
    FileLog log("Log.txt");

    pr.addObserver(view);
    pr.addObserver(log);

An observer implements `ISimulatorObserver`:

- `onStep()` receives the description of every step;
- `onTransfer()` is called before a value moves. It receives the elements the value comes from and the
  element it goes to: MAR and the address bus, or X and IR together and MAR for indexed addressing. For
  a constant, such as E = 1, the list of sources is empty;
- `onElementChanged()` is called after the change and receives the element that has the new value.

An element tells its name and its value itself, so an observer needs no casts. The console uses only
`onStep()`. `Simulator` is an observer too: it turns all three into events for the window, which marks the source and the
destination.

Any number of observers can be added, and without them the core works in silence. The test uses an
observer of its own and also checks the sources and destinations of whole instructions.

### Design patterns

| Pattern | Where |
|---|---|
| Command | `PerformAssemblerCommand` and its 20 derived classes; `Command` for what the window asks the simulator |
| Memento | `ProgramRunning::Memento`, kept by `History` |
| Producer–consumer | `ThreadSafeQueue` in both directions of `Channel` |
| Factory | `PerformAssemblerCommand::get()` gives the object for an opcode from a dictionary; there is one for every instruction |
| State | `RunState`: `StoppedState`, `RunningState` and `PausedState` |
| Observer | `ISimulatorObserver` and `Notifier` |
| Dependency injection | `main()` creates the computer and the observers and passes them to `ProgramRunning`; the `main()` of the window does the same with its parts |

There are no singletons. Computers share no data, so a program can create several of them;
`tests/test_running.cpp` runs two at once.

---

## Current state

All 20 instructions work:

| | Instructions |
|---|---|
| Copying | `LDA` `LDX` `LDSW` `STA` `STX` `STSW` |
| Calculation | `ADD` `SUB` `AND` `OR` `SHL` `CMP` |
| Control | `JMP` `JE` `JG` `JL` `HLT` `IRET` |
| Input and output | `IN` `OUT` |

Ports and interrupts are set in the window. The console program only runs the sample from `Source.cpp`.

The window has been built and tried only on Windows so far. The core and the tests are built on Linux too.

The run ends with a message if a program reads an instruction or an empty cell as a number, or uses an address outside the
memory (0–32767) or a port other than 0–3.

## Tests

`tests/test_reference.cpp` runs nine programs, which use all 20 instructions, and compares the log, the registers, the flags and all
32768 memory cells with results recorded from my [C# version](https://github.com/IliaRakhlevski/PEMIC-Simulator).
The accepted differences in wording are listed in the test.

`tests/test_commands.cpp` checks instructions one by one: the flags, every bit of SW, every port, the return from
an interrupt.

`tests/test_ticks.cpp` checks what every instruction changes on each tick, the fetch and interrupt cycles, pause in the
middle of an instruction, steps, and two computers on one clock.

`tests/test_errors.cpp` checks the mistakes that were found and fixed: flags of large numbers, wrong programs,
wrong addresses, interrupts.

`tests/test_word.cpp` checks the opcodes of all 20 instructions, as given in the book, and how
instructions and numbers are packed into a word of 24 bits.

`tests/test_queue.cpp`, `test_simulator.cpp` and `test_history.cpp` check the work in two threads and the steps back: after
every step the computer must be exactly as it was.

`tests/test_origin.cpp` checks the answers to "why does it hold this value?", also after going back.

`tests/test_help.cpp` takes the programs from the Help pages and runs them, so the examples cannot become wrong.

## Building

**Visual Studio 2026.** Open `PEMIC Simulator Logic.sln` and build the `x86` configuration.

- `PEMIC Simulator Logic` runs the sample program written in `Source.cpp`;
- `PEMIC Tests` runs the tests.

**CMake 3.15 or newer, on Linux or Windows:**

    cmake -B build
    cmake --build build --config Debug
    ctest --test-dir build --build-config Debug --output-on-failure

**The window** needs CMake and Qt 6 (Widgets) and is off by default:

    cmake -B build/gui -DPEMIC_GUI=ON -DCMAKE_PREFIX_PATH=<path to Qt 6>
    cmake --build build/gui --config Release --target pemic_gui

On Windows it is linked with the static C++ runtime and expects a static Qt, for example `qtbase` from vcpkg with the
triplet `x64-windows-static`. The result is one `.exe` file without DLLs.

Every push is built and tested by GitHub Actions on Linux with GCC and Clang and on Windows with MSVC.
Two more Linux builds run the tests with sanitizers: one with AddressSanitizer and UndefinedBehaviorSanitizer, where
memory leaks are errors too, and one with ThreadSanitizer. The window is not built there yet.

---

## License

The code of this project has the [MIT License](LICENSE.txt).

The window uses [Qt 6](https://www.qt.io) under the GNU Lesser General Public License, version 3. In the Windows program Qt is
linked statically, which the license allows if everybody can build the program with a changed Qt. Here
everybody can: the code of both is open, and [Building](#building) says how. The license texts and the software that is
inside Qt are in [licenses](licenses), and in the program under Help → About this program.

The core, the console program and the tests use no third-party software.

---

## History

- **2008–2009** – the first version, in C# with Windows Forms, was my B.Sc. final project:
  [PEMIC-Simulator](https://github.com/IliaRakhlevski/PEMIC-Simulator).
- **2015–2016** – I started this C++ core and did not finish it.
- **2026** – with the help of AI tools the core was modernized to C++17 and finished, and the window, the steps back and
  Help were added. The C# version serves as the reference for the behaviour of the core.
