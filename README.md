# PEMIC Interactive Computer Simulator

[![CI](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/actions/workflows/ci.yml/badge.svg)](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/actions/workflows/ci.yml)

**See how a computer works inside.** Write a small program in assembly language, run it tick by tick, and watch every value move
between the registers, the buses, the memory and the ALU, forward **and back**.

**[Download for Windows](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/releases/latest)** ·
**[Watch the demo](docs/media/PEMIC-Interactive-demo.mp4)** (under 2 minutes, no sound) ·
**[Beginner's Guide](docs/guide/guide.md)** ·
**[Architecture](docs/architecture/architecture.md)**

![The window: the assembly editor, the buttons, the computer with a value moving from the ALU to register A, the log, and Help that explains why register A holds 3000](docs/images/window.png)

## What is special

- **Go back in time.** A command, a tick or a single movement can be undone, and the whole computer returns with it.
- **Ask any part why.** Right-click a register, a flag, a bus or a memory cell: Help says what it is, what it holds
  now, where that value came from and when.
- **Look at the bits.** One switch shows all the values as bits, and a command and a number look the same.
- **Interfere.** Change a memory cell, a port or an interrupt by hand and see what the program does.

## Try it

1. Download the zip whose name begins with `PEMIC-Interactive` from the
   [latest release](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/releases/latest), unzip it and run the program. Nothing has to be installed.
2. Press F1. At the end of the contents choose "Add two numbers" and press "Open in the editor".
3. Press Forward next to Tick a few times and watch the numbers travel. Back undoes a tick.
4. Right-click register A and choose "What is A?".
5. Press Run. The program goes to its end, and cell 100 holds the result, 3000.

It needs 64-bit Windows 10 or 11. The program has no digital signature, so Windows may show "Windows protected your PC": press **More info**, then
**Run anyway**. There is no ready program for Linux and macOS.

## Read more

| | For whom | What is inside |
|---|---|---|
| **[Beginner's Guide](docs/guide/guide.md)** ([PDF](docs/guide/guide.pdf)) | those who have never looked inside a computer | how the machine is built, its language with all 20 instructions, and how to write programs of your own |
| **[Architecture](docs/architecture/architecture.md)** ([PDF](docs/architecture/architecture.pdf)) | programmers | how the code is built, why so, and how to add something of your own |

Help inside the program has all the instructions and parts of the computer too, with seven examples that open with one click.

## How it is built

![Three parts: the GUI with MainWindow and RunController, the Channel with a queue of commands and a queue of events, and the Core with Simulator and Computer. Commands go from the GUI to the core, events come back. The GUI and the core work in different threads](docs/images/architecture/overview.svg)

- **C++17.** The core uses only the standard library. The window is written with Qt 6.
- **Two threads that share only messages.** The computer works in a thread of its own, so the window never freezes, even at full speed.
- **Steps back** with snapshots: up to 10000 ticks are remembered.
- **Tests.** Nine programs with all 20 instructions are compared with the original C# version: the log, the registers, the flags and all 32768 memory cells. The programs
  from Help and from the guide are tested too.
- **CI on every push:** GCC, Clang and MSVC, with the address, undefined behavior and thread sanitizers.
- **Design patterns:** Command, Observer, Strategy, Flyweight, State, Memento, Producer–consumer, Dependency injection, Model/View.
  [Where each of them is and what for](docs/architecture/architecture.md#7-design-patterns).

**To build the core and run the tests**, on Linux or Windows:

```
cmake -B build
cmake --build build --config Debug
ctest --test-dir build --build-config Debug --output-on-failure
```

The window needs Qt 6 and has been built only on Windows so far: see [How to build it](docs/architecture/architecture.md#9-how-to-build-it).

## Where it comes from

**The computer is not my design.** PEMIC (Pedagogical Model of Instruction Computer) is described in the textbook by Dr. Arie Pikaz,
*Computer Organization and Programming* (ארגון המחשב ותכנותו, in Hebrew), The Open University of Israel, 1999: volume 1, chapter 3, pages 75–179.

- **2008–2009** – the first version, in C# with Windows Forms, was my B.Sc. final project:
  [PEMIC-Simulator](https://github.com/IliaRakhlevski/PEMIC-Simulator).
- **2015–2016** – I started this C++ core and did not finish it.
- **2026** – with the help of AI tools the core was modernized to C++17 and finished, and the window, the steps back, Help and the documents
  were added.

## License

The code has the [MIT License](LICENSE.txt). The window uses [Qt 6](https://www.qt.io) under the GNU Lesser General Public License, version 3. In the Windows
program Qt is linked statically, which the license allows if everybody can build the program with a changed Qt. Here everybody can: the code of
both is open. The license texts and the software that is inside Qt are in [licenses](licenses), and in the program under Help → About this
program.
