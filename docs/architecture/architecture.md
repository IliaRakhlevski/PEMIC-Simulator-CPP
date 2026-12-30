# Architecture

How the code of PEMIC Interactive Computer Simulator is built, for programmers. We go from the top down: first the whole
program, then each of its parts.

What the simulated computer is and how it works is explained in the [Beginner's Guide](../guide/guide.md).

**[Download this document as PDF](architecture.pdf)** to read it offline.

1. [The whole program](#1-the-whole-program)
2. [The core](#2-the-core)
3. [The channel](#3-the-channel)
4. [The GUI](#4-the-gui)
5. [All together: one tick](#5-all-together-one-tick)
6. [Why it is built this way](#6-why-it-is-built-this-way)
7. [Design patterns](#7-design-patterns)
8. [Tests](#8-tests)
9. [How to build it](#9-how-to-build-it)
10. [How to add something of your own](#10-how-to-add-something-of-your-own)

At the end there is an [appendix](#appendix-details-of-the-simulated-computer) with details of the simulated computer.

---

## 1. The whole program

The program has three parts.

![Three parts: the GUI with MainWindow and RunController, the Channel with a queue of commands and a queue of events, and the Core with Simulator and Computer. Commands go from the GUI to the core, events come back. The GUI and the core work in different threads](../images/architecture/overview.svg)

- **The core** is the simulated computer and everything that makes it work. It performs the program and knows nothing about
  windows and buttons.
- **The GUI** is the window. It shows what happens in the computer and passes on what the user wants. It never touches
  the computer itself.
- **The channel** stands between them. It is the only thing they share.

### How information goes

It goes in a circle, in two kinds of messages:

- a **command** goes from the GUI to the core and says what to do: load a program, run, pause, one tick forward, one tick back;
- an **event** goes from the core to the GUI and says what has happened: a tick began, a value moved to a register, the run
  is paused.

For example, the program is paused and you press Forward next to Tick:

1. The GUI puts the command "one tick forward" into the channel. It does not wait for an answer.
2. The core takes the command and performs one tick. For every value that moves it puts an event into the channel.
3. The GUI looks into the channel about 60 times a second. It takes the events and shows them: the source blue, the
   destination red, a new line in the log.

### Why it is divided this way

- **The window never freezes.** The core works in a thread of its own. Even when a program runs at full speed or never
  ends, the buttons answer.
- **The core works without the window.** It is standard C++17 without Qt. The console program and many of the tests use it
  directly, with neither a window nor a channel.
- **Each part can be changed alone.** Another window, for example, would only have to send the same commands and
  understand the same events.

### Where it is in the code

| Part | Directories |
|---|---|
| Core | `Computer Logic Elements`, `ALU Operations`, `Assembler Program`, `Observer`, `Simulator` |
| Channel | `Channel.h`, `Commands.h` and `Events.h` in `Simulator`, and the queue in `Threads` |
| GUI | `app/gui`, and the pages of Help in `app/help` |

The three parts meet in one place only, in `main()` of the window (`app/gui/main.cpp`):

```cpp
Computer computer;                        // core
Channel channel;                          // channel
Simulator simulator(computer, channel);   // core

RunController controller(channel);        // GUI
MainWindow window(controller);            // GUI
```

`Simulator` and `RunController` stand at the two ends of the channel. Both receive the same channel, and neither knows
that the other exists.

The GUI does call a few functions of the core directly: the compiler with its table of instructions, and those that put the answer to "Why does it hold this
value?" into words. They only work with text and do not touch the computer. The mistakes appear in the editor at once, and only a correct program goes through the channel.

---

## 2. The core

The core is a chain: orders go down from one class to the next, and the lowest one, `Computer`, holds all the values.

![The core. Program text goes to Compiler, and the program from it to ProgramRunning. Simulator takes commands from the Channel and gives ticks to ProgramRunning, which gives them to ControlUnit. ControlUnit calls t0, t1 or t2 of a command class, which calls its micro-operations; it gives two numbers to DataOperation and receives the result and the flags; it reads and changes the values in Computer. Steps and changes go through Notifier to Simulator, which sends events to the Channel](../images/architecture/core.svg)

| Class | What it does |
|---|---|
| `Compiler` | checks the text of a program and turns it into numbers and instructions |
| `Simulator` | lives in its own thread, takes the commands from the channel, decides when to go on and when to stop, goes back |
| `ProgramRunning` | loads one program into the memory and runs it |
| `ControlUnit` | performs one tick: fetch, execute or interrupt |
| Command classes | 20 classes, one for every instruction, for example `PerformAssemblerCommandLDA`: what it does on t0, t1 and t2 |
| `DataOperation` | one operation of the ALU |
| `Computer` | holds all the parts of the machine and their values. It does nothing by itself |
| `Notifier` | tells everybody who listens what has happened |

Four things in this picture are worth a closer look:

- **Command classes work together with `ControlUnit`.** `ControlUnit` finds the class of the instruction and calls its `t0()`, `t1()`
  or `t2()`. The class knows only *what* must be done, so it calls `ControlUnit` back: "put the address into MAR", "read the memory into
  MBR". These small actions are the micro-operations.
- **Where is t3?** Every cycle has four ticks, t0 – t3, but on t3 all the instructions do the same: the flags E and F change, and the next
  cycle can begin. So `ControlUnit` does it itself, and the classes have only the ticks on which the instructions differ.
  (`HLT` never comes to t3: it stops the computer on t0.)
- **The compiler works before the run.** It gets the text a person wrote and gives a program or a list of mistakes. In the window
  the program comes to the core through the channel, inside the command "load".
- **News comes back up through `Notifier`.** `Computer` and `ControlUnit` do not know who listens to them: the simulator, a log
  file or a test.

We begin at the bottom, with the smallest thing.

### 2.1 Word: one value

`Word` is 24 bits: the content of a register, a bus or a memory cell. The same bits can be a number or an instruction, as in
a real computer:

![The 24 bits of LDA 0 99: eight bits of the opcode, one bit IX and fifteen bits of the address](../images/architecture/word.svg)

A word is made from a number or from an instruction, and it can be read as both:

```cpp
Word number  = Word::fromNumber(-5);
Word command = Word::fromCommand(Opcode::LDA, false, 99);   // LDA 0 99

command.getAddress();   // 99
command.getNumber();    // 655459, the same bits
```

**One type for everything.** An instruction travels over the data bus to MBR in the same way as a number. The
registers and the buses do not ask what is inside.

**A word remembers what it is.** The bits alone do not tell whether they are `LDA 0 99` or the number 655459. So besides the 24 bits
a word has one more small field, `kind`:

| `kind` | The word is | Shown as |
|---|---|---|
| `DATA` | a number | `655459` |
| `COMMAND` | an instruction | `LDA 0 99` |
| `EMPTY` | nothing, an empty memory cell | |

A real computer has no such field. The simulator needs it for two things: to show the word as the right text, and to stop a program
that takes an instruction or an empty cell for a number. The calculations use only the bits.

**It is a small value.** A word is copied like an `int`. A register and the memory cell its value came from share
nothing, so changing one cannot change the other.

### 2.2 Element: a place for a value

Everything that can hold a value is an element of the computer:

![ComputerLogicElement is the base of ComputerLogicBuffer, ComputerLogicMemory and ComputerLogicINTReg; every memory cell is a ComputerLogicBuffer](../images/architecture/elements.svg)

- `ComputerLogicElement` is the base. It has a name, such as "Register PC", and shows its value in two forms: as text and as
  bits.
- `ComputerLogicBuffer` holds one `Word`. A register, a flag, a bus, a port and a memory cell are all the same class. They
  differ only in the name, the kind and the number of bits.
- `ComputerLogicMemory` is a list of 32768 such cells. It can also write down what every changed cell held before. This is
  needed to go back.
- `ComputerLogicINTReg` is register INT. It has 256 bits, which do not fit into a `Word`, so it is a class of its own.

An element tells about every change by itself:

```cpp
void ComputerLogicBuffer::setValue(const Word &newValue)
{
  value = newValue;
  notifyChanged();
}
```

So nobody can change a register and forget to say so.

### 2.3 Computer: all the elements together

`Computer` holds the whole machine: 29 buffers (registers, flags, buses, ports and the registers of the ALU), register INT and the memory.
Each is an ordinary member with its own name:

```cpp
ComputerLogicBuffer m_RegA { m_Notifier, ElementType::REGISTER, DATA_REG_SIZE,    "Register A"  };
ComputerLogicBuffer m_RegPC{ m_Notifier, ElementType::REGISTER, ADDRESS_REG_SIZE, "Register PC" };
```

**One list for all.** Sometimes all 29 are needed at once: to reset them, to take a snapshot, to return to it. To keep the code from
repeating 29 names each time, `Computer` has one list of them. It is a list of pointers to members: each says *which* register, but not of
which computer, so one list serves every computer.

```cpp
void Computer::resetAll()
{
  for (BufferPointer buffer : buffers)
    (this->*buffer).clearValue();
  m_RegINT.clearValue();
  m_Memory.clearMemory();
}
```

**A snapshot, to go back.** The user can press Back and return to an earlier moment. For this the simulator takes a snapshot of the
computer before every tick:

- `getState()` copies the values of the 29 buffers and of INT;
- `setState()` puts them back when the user presses Back.

The memory is not in the snapshot: to copy 32768 cells before every tick would be too much. A tick changes one cell at most, so
the memory only writes down which cell was changed and what it held before.

**No global computer.** `Computer` is an ordinary object and there may be several, each with its own `Notifier`. One of
the tests runs two at the same time.

### 2.4 ControlUnit: one tick

`Computer` only holds values. `ControlUnit` is the one who moves them. It has one main function, `tick()`, and one call performs one
tick.

To know what to do, it looks at two things: which cycle is going on, and which of its four ticks comes next.

![Three cycles of four ticks. Fetch is always followed by Execute. After Execute comes Fetch, or Interrupt if an interrupt waits. After Interrupt comes Fetch](../images/architecture/cycles.svg)

**The cycle is not stored anywhere else.** The flags E and F of the simulated computer tell it, as in the book, so the picture
on the screen and the real work cannot disagree. `ControlUnit` itself remembers only the number of the next tick, how many ticks have passed,
and whether `HLT` has stopped it.

**It does not know when the ticks come.** `tick()` performs one tick and returns. Whether the next one comes at once, in a
second or after a click is decided above, in `Simulator`. That is why pause, one step and full speed need no special code
here.

**Micro-operations.** A tick is made of small actions: copy PC to MAR, put MAR on the address bus, read a cell. Each is a
function of `ControlUnit`, and most of them end in the same place:

```cpp
void ControlUnit::copyValue(const std::string &text, const ComputerLogicBuffer &from, ComputerLogicBuffer &to)
{
  announceTransfer(text, { &from }, to);
  to.setValue(from.getValue());
}
```

First it tells what is going to move, from where and to where, and only then changes the value. This is how the window knows which
cell to paint blue, which one red, and what to write under the computer.

**Mistakes of the program.** If the program asks for something impossible, such as `LDA 1 32767` when X = 5 (there is no cell 32772), the
micro-operation throws a `ProgramError`. `ProgramRunning` catches it, reports the message and ends the run. The simulator itself goes on working.

### 2.5 Command classes: what an instruction does

There are 20 instructions, and each has a class of its own with the functions `t0()`, `t1()` and `t2()`. Many instructions do
the same on some of the ticks. The eight that take an operand from the memory, for example, all begin with its address. So the common ticks are written
once, in the classes above them:

![PerformAssemblerCommand is the base of Read, Write and nine other classes. ALU and LDA, LDX, LDSW are kinds of Read; STA, STX, STSW are kinds of Write; ADD, SUB, AND, OR, CMP are kinds of ALU](../images/architecture/commands.svg)

The picture has short names. In the code each begins with `PerformAssemblerCommand`: `PerformAssemblerCommandRead`,
`PerformAssemblerCommandLDA`.

The five classes of the ALU have no code at all: they differ only in the calculation, and `ControlUnit` chooses it by the opcode.

This is all that `LDA` adds. Its t0 and t1 come from `Read`:

```cpp
void PerformAssemblerCommandLDA::t2(ControlUnit &cpu, const Word&) const
{
  Computer &computer = cpu.getComputer();
  cpu.copyValue("Copy value " + computer.m_RegMBR.getValueText() + " from register 'MBR' to register 'A'",
    computer.m_RegMBR, computer.m_RegA);
}
```

**How the class is found.** `ControlUnit` has no long list of "if it is LDA, do this". It takes the opcode from IR and asks
`PerformAssemblerCommand::get()`, which has a dictionary: an opcode and its object. Then it calls `t0()`, `t1()` or `t2()` of this
object, and C++ itself chooses the function of the right class.

**One object is enough.** The objects have no data of their own. They receive the control unit and the instruction as parameters, so one
object of `LDA` serves every `LDA` in every program, on any computer.

For example, `ADD 99`:

| Tick | Who does it | What happens |
|---|---|---|
| t0 | `Read` | 99 goes from IR to MAR |
| t1 | `Read` | cell 99 goes over the data bus to MBR |
| t2 | `ALU` | MBR and A go to the ALU, the result comes to A, the flags are set |
| t3 | `ControlUnit` | E = 0, F = 1: the next instruction can be fetched |

### 2.6 DataOperation: the ALU

`DataOperation` performs one calculation. It gets two numbers and gives the result and the four flags. It knows nothing about registers:
`ControlUnit` brings the numbers and takes the result away.

**It calculates bit by bit**, as the hardware does. A number becomes an array of 24 bits (the class `Data`), and an addition goes from the
lowest bit to the highest with a carry, as on paper:

```cpp
int carry = 0;
for (int i = 0; i < Word::SIZE; i++)
{
  const int sum = dataA.getBits()[i] + dataMBR.getBits()[i] + carry;
  result.getBits()[i] = sum % 2;
  carry = sum / 2;
}
```

It would be shorter to write `a + mbr`. But this is a program that shows how a computer works inside, and here the carry, for example, is not
invented afterwards: it is what is left after the last bit.

| Flag | When it is 1 |
|---|---|
| S | the highest bit of the result is 1: the number is negative |
| Z | the result is 0 |
| C | `ADD`: a carry was left after the last bit; `SUB`, `CMP`: a borrow was left; `SHL`: the bit that went out was 1 |
| O | the exact result does not fit into 24 bits |

`AND` and `OR` always set C and O to 0. `CMP` is the same as `SUB`, only its result is not copied to A.

### 2.7 Compiler: from text to words

A person writes text, and the computer understands only words of 24 bits. The compiler stands between them. It goes through the text line
by line:

![The line 101 LDA 98 is split into three parts, they are checked and become a Word, and the Word with its address becomes an AssemblerLine](../images/architecture/compiler.svg)

The result is a `CompiledProgram`: the address to start from, the list of lines and the list of mistakes.

**All the mistakes at once.** A wrong line does not stop the compiler: it writes down the mistake with the number of the line and goes on.
So the editor can mark every wrong line, not only the first one. (Only a mistake in the first two lines, the start address and the number of lines, stops it at once.) For the line `102 ADDD 99` the message is:

```
Error, line '102 ADDD 99': First operand must be command
```

A program with mistakes never comes to the computer.

**One list of the instructions.** `InstructionTable` has one line for every instruction: its opcode, its name and what is written after the
name.

```cpp
{ Opcode::LDA,  "LDA",  OperandFormat::MODE_AND_ADDRESS },
{ Opcode::JMP,  "JMP",  OperandFormat::ADDRESS },
{ Opcode::HLT,  "HLT",  OperandFormat::NONE },
```

The compiler uses it to turn a name into an opcode. The same table turns a word back into the text `LDA 0 98` for
the screen and the log. The editor of the window takes from it which words to color as instructions.

### 2.8 ProgramRunning: one run of a program

`ControlUnit` performs a tick, but it does not know what a program is, where it begins and when it ends. This is the work of
`ProgramRunning`. It connects one compiled program with one computer:

1. **Loads.** It clears the computer and puts every line into its memory cell.
2. **Starts.** It writes the start address to PC and sets E = 0, F = 1, so the first cycle is Fetch.
3. **Gives ticks** to `ControlUnit`, one at a time.
4. **Ends** the run when `HLT` was performed, when PC comes to a cell without an instruction, or when the program made
   a mistake (`ProgramError`).

**How it works with `ControlUnit`.** `ProgramRunning` owns a `ControlUnit`, and both work with the same `Computer`:

![ProgramRunning calls tick() of ControlUnit and learns from it which tick is next, whether HLT has stopped it, and about a ProgramError. Before the run it puts the program and the start address into Computer, and before every fetch it looks whether there is an instruction at PC. ControlUnit reads the instruction and the values from Computer and writes new values there](../images/architecture/program-running.svg)

They do not pass the program to each other. `ProgramRunning` puts it into the memory of the computer and the start address into PC. From then
on `ControlUnit` finds everything there, as a real processor does: it takes the address from PC, reads the cell and performs what
is written in it. So `tick()` has no parameters and returns nothing.

After a tick `ProgramRunning` only has to know whether to go on:

```cpp
if (cpu.getCounter() == 0 && !beginCycle())   // t0 comes, but there is no instruction at PC
{
  end();
  return;
}

cpu.tick();
if (cpu.isHalted())                           // it was HLT
  end();
```

The third way to end is a `ProgramError`: it flies out of `tick()` as an exception and is caught here.

This is a whole run in code. The console program does the same, and first checks that there are no mistakes:

```cpp
Computer computer;
ConsoleView view;

ProgramRunning pr(computer, Compiler::getCompiledProgram(text));
pr.addObserver(view);
pr.loadProgToMemory();
pr.run();
```

**Stopped, running or paused.** The same function must do different things at different moments: `start()` begins a stopped program but
continues a paused one. Instead of an `if` in every function, each state is a small class that knows what to do:

![Three states. start() leads from Stopped to Running, pause() from Running to Paused, start() from Paused back to Running. tick() or step() in Stopped starts the program and pauses it. When the program ends, both Running and Paused become Stopped](../images/architecture/states.svg)

| Function | Stopped | Running | Paused |
|---|---|---|---|
| `start()` | begins the program | nothing | continues |
| `pause()` | nothing | pauses | nothing |
| `tick()` | begins, one tick, pauses | one tick | one tick, still paused |
| `step()` | begins, one instruction, pauses | to the end of the instruction | to the end of the instruction, still paused |

`ProgramRunning` keeps a pointer to its state and passes every call to it. The states have no data, so there is one object of each for
all computers.

In the window only `start()` and `tick()` are used. A pause there is more exact, even in the middle of a tick, so `Simulator`
does it itself.

### 2.9 Notifier: how the core tells what happens

The core prints nothing and draws nothing. When something happens, it tells `Notifier`, and `Notifier` tells everyone who has asked for it.
They are called observers:

![ControlUnit reports steps and transfers, the elements report changes, all to the Notifier. It tells every observer: Simulator, ConsoleView, FileLog and the tests](../images/architecture/observers.svg)

There are three kinds of news, and for one movement they usually come in this order (a few small movements have no text):

| Function of the observer | When | What it receives |
|---|---|---|
| `onStep()` | something is going to happen | the text: "Copy value 98 from register 'MAR' to memory address bus" |
| `onTransfer()` | just before the value moves | from which elements and to which one |
| `onElementChanged()` | just after | the element with its new value |

An observer takes only what it needs. `ConsoleView` needs only the text, so this is the whole class:

```cpp
class ConsoleView : public ISimulatorObserver
{
public:

  void onStep(const std::string &text) override
  {
    std::cout << text << std::endl;
  }
};
```

**Why it is done this way.** The core knows only the interface `ISimulatorObserver`, not the console, the file or the window. To send the
news to a new place, one writes a new observer, and nothing in the core changes. The tests use this too: they listen to a run and
compare it with what must happen. And without any observers the core simply works in silence.

### 2.10 Simulator: the one who controls it all

`ProgramRunning` can run a program, but it cannot wait, stop in the middle of a tick, go back or talk with a window. `Simulator` adds all
this. It stands at the top of the core and is the only one there who knows about the channel:

![Simulator takes commands from the Channel and sends events to it. It loads, starts, ticks and moves back ProgramRunning, which gives it snapshots and tells whether it has ended. From ControlUnit it learns the cycle and the tick. In Computer it makes the changes by hand and reads all the values. ProgramRunning gives ticks to ControlUnit, which writes new values to Computer. The Notifier tells Simulator about steps, transfers and changes](../images/architecture/simulator.svg)

| Neighbor | What `Simulator` does with it |
|---|---|
| `Channel` | takes commands from it and puts events into it |
| `ProgramRunning` | owns it and makes a new one for every loaded program. Starts it, gives it ticks, asks it for snapshots and gives them back |
| `ControlUnit` | never gives it orders, this is the work of `ProgramRunning`. Only asks which cycle and which tick it is |
| `Computer` | receives it from outside, and passes it on to `ProgramRunning`. Reads all the values when the window has to show everything at once. Writes only what the user changes by hand: a memory cell, a port or an interrupt |
| `Notifier` | listens as an observer, and turns the news into events for the window |

It also has three helpers of its own. `Clock` says how long to wait before the next movement. `History` keeps the snapshots. `Origins` remembers
where every value came from.

**Its own thread.** `Simulator` starts a thread when it is created and ends it when it is destroyed. While it lives, nobody else may touch the
computer. This is the whole life of the thread, without the handling of errors:

```cpp
while (!isClosing)
{
  if (newProgram)
    loadNewProgram();
  else if (target)                // where to go back to
    goBack();
  else if (goal == Goal::NONE)    // nothing to do: sleep until a command comes
    executeCommand(channel.commands.waitPop().value_or(nullptr));
  else
    performTick();
}
```

**A goal.** The commands Run and Forward do not perform ticks themselves, they only set a goal: go on to the next movement, to the end of the tick, to the end of the
instruction or to the end of the program. The thread performs ticks until the goal is reached. So Movement, Tick, Command and Run are one and the same code
with four different goals.

#### Waiting in the middle of a tick

One tick can move several values, and in the window each movement is seen separately. So the simulator must be able to stop inside a tick. But
`tick()` is an ordinary function: it goes to its end and returns. How can it be stopped halfway?

The answer is that `Simulator` is an observer. Before every movement `ControlUnit` tells everyone what it is going to move, and does not go on
until all the observers have returned:

![Simulator calls tick() of ProgramRunning, which calls tick() of ControlUnit. Before it moves a value, ControlUnit tells the Notifier, which calls onTransfer() of Simulator. There Simulator waits](../images/architecture/waiting.svg)

So `Simulator` simply does not return from `onTransfer()` until the next movement is allowed. While it is there, `tick()` stands
still too. Neither `ControlUnit` nor `ProgramRunning` knows about it: for them it is one long call.

It waits for one of two things:

- during a run, for the delay to pass (without a delay it goes on at once);
- in a pause, for a command from the channel.

In both cases it performs the commands that come. So Pause and a new delay work at once, not after the current tick.

It stops **before** a movement and not after it. Then the window shows exactly what the computer holds at this moment.

If the user loads another program or presses Back in the middle of a tick, the tick is not broken off. It goes to its end quickly and in
silence, without waiting and without events, and only then the simulator does what was asked.

#### Going back

A computer cannot work backwards: after `LDA 98` nobody knows what was in A before. So the simulator does not try to undo an instruction. It remembers.

Before every tick it asks `ProgramRunning` for a snapshot (in the code a `Memento`) and puts it into `History`. In a snapshot there are the values
of the 29 buffers and INT, the number of the tick, the state of the run and the memory cells that this tick changed, with what they held
before.

Suppose tick 16 has just ended and the user presses Back next to Tick. The computer must be as it was after tick 15:

![Snapshots S14, S15 and S16 stand before ticks 14, 15 and 16. Back returns the computer to snapshot S15, and then tick 15 is performed again at once](../images/architecture/back.svg)

1. The simulator returns the snapshots one after another, beginning with the last: S16, then S15. Now the computer is as it was *before* tick 15.
2. It performs tick 15 again, without delays.

**How a movement is remembered.** There is no snapshot for a movement. For every tick `History` keeps two things: the snapshot before the
tick, and *how many* movements of this tick are already done. This is enough.

For example, the second tick of Fetch has five movements. Three are done, and the user presses Back next to Movement. The computer
must be as it was after the second one:

![A snapshot stands before the tick with five movements. Three are done. Back returns the computer to the snapshot, and the first two movements are performed again](../images/architecture/back-movement.svg)

The simulator returns the snapshot, performs the first two movements again without delays, and stops there. A tick always does the same
if it begins with the same values, so the result is exactly what was there before.

**All three buttons work this way.** Only the place to return to is different:

| Back next to | Which snapshot is returned | What is performed again |
|---|---|---|
| Movement | the one before this tick | the movements already done, without the last one |
| Tick | the one before the previous tick | the whole previous tick |
| Command | the one before the last tick of the previous instruction | this whole tick |

If only one movement of the tick was done, there is nothing left to perform in it. Then Back next to Movement leads to the end of the tick before.

**Why is a whole tick performed again**, if there is a snapshot right after it? For the window. It receives the events of this tick once more, so it shows
not only the values, but also which cells were blue and red.

**Changes by hand** are remembered in `History` too, with the place where they were made. When a tick is performed again, they are made again at the same
place.

`History` keeps the last 10000 ticks and forgets the oldest. It does not look into a snapshot: only `ProgramRunning` can, everybody else can
only keep it and give it back.

#### Why does it hold this value?

The user can right-click a register and ask why it holds this value. `Origins` has the answer ready. With every movement the simulator writes down
for the destination:

- from which elements the value came and what they held;
- which instruction was performed, and from which cell;
- on which tick.

When the question comes, the simulator sends this record as an event, and the function `explain()` turns it into words: "It came from Result in the ALU.
When: ADD 0 99 from cell 102 was performed, tick 15."

Going back restores these records together with the computer, so the answer always fits what is on the screen.

#### Mistakes

There are two kinds, and they are treated differently:

- **a mistake of the user's program**, such as an address outside the memory. `ProgramRunning` catches it, the run ends with a message, and the
  user can look at the computer and go back;
- **a mistake in the simulator itself**, an exception that nobody expected. The thread catches it, sends the message to the window and
  throws the program away. The window goes on working and another program can be loaded.

---

## 3. The channel

The window works in one thread and the core in another. If both used the same data at the same time, one could read a value while the
other is changing it. So they share nothing except the channel, and pass messages through it:

![RunController puts commands into the queue of commands with push(), and Simulator takes them with waitPop(). Simulator puts events into the queue of events with push(), and RunController takes them with takeAll()](../images/architecture/channel.svg)

The whole class is two queues:

```cpp
struct Channel
{
  ThreadSafeQueue<std::unique_ptr<Command>> commands;   // to the simulator
  ThreadSafeQueue<Event> events;                        // from the simulator
};
```

(The constructor, which sets the limit of the second queue, is left out here.)

The channel does nothing by itself and belongs to neither side. `main()` creates it before both of them, so it lives longer than both.

### 3.1 Commands: what to do

| Command | When the GUI sends it |
|---|---|
| `LoadCommand` | Compile without mistakes, New Run, or Run after the program has ended. Carries the whole compiled program |
| `RunCommand`, `PauseCommand` | Run, Pause |
| `ForwardCommand`, `BackCommand` | Forward and Back, with the size: a movement, a tick or an instruction |
| `ChangeByHandCommand` | the user changed a memory cell, a port or an interrupt |
| `SetDelayCommand` | the delay was changed |
| `SendStateCommand` | the GUI needs all the values at once |
| `SendOriginCommand` | "Why does it hold this value?" |

Each command is a small object with one function, `execute()`. For example, the whole `PauseCommand`:

```cpp
class PauseCommand : public Command
{
public:
  void execute(ICommandTarget &target) override { target.pause(); }
};
```

**Who is the target?** The one to whom the command is addressed, and here it is `Simulator`. For Pause it goes like this:

![Simulator, which took the command from the queue, calls execute(*this) of PauseCommand, and PauseCommand calls target.pause(), which is a function of Simulator. Simulator implements the interface ICommandTarget, and PauseCommand sees only this interface](../images/architecture/command-target.svg)

1. `Simulator` takes the command from the queue and calls `command->execute(*this)`. It gives itself as the target, and does not ask which command
   it is.
2. `PauseCommand` calls `target.pause()`. The target is `Simulator`, so its function `pause()` is performed.

**Why is it not simply `Simulator &target`?** `ICommandTarget` is an interface with nine functions, one for every command: `load()`, `run()`, `pause()` and so
on. A command sees only them and nothing else of `Simulator`. And the commands do not depend on the class `Simulator` at all: anyone who has these nine
functions can be the target.

`Simulator` implements the interface privately. So nobody can call `pause()` on it directly from another thread by mistake: the only way is to put
a command into the queue.

### 3.2 Events: what has happened

| Event | What it tells | May be lost |
|---|---|---|
| `TextEvent` | a line for the log | yes |
| `TickStarted`, `TickEnded` | a tick began or ended | yes |
| `MovementEvent` | a value came to an element: from where, to where, the new value | yes |
| `HistoryEnded` | cannot go back further | yes |
| `StatusEvent` | ready, running, paused, finished | no |
| `StateEvent` | all the values at once | no |
| `ChangedByHand` | a change by hand was made | no |
| `TicksCancelled` | a step back: these ticks do not count any more | no |
| `OriginEvent` | the answer to "Why?" | no |

An event does nothing, it only carries data. The data are **copies**: names and values as text, never a pointer to a register. So the window can read an
event calmly, while the computer has already gone on.

### 3.3 The queue

Both queues are the same class, `ThreadSafeQueue`. A lock (`std::mutex`) lets only one thread at a time touch it. The two sides
take from it in different ways:

- **`Simulator` sleeps on it.** `waitPop()` waits until a command comes. In a pause the thread uses no processor time at all.
- **The GUI never waits.** Every 16 milliseconds `takeAll()` takes everything that has come, in one go. If there is nothing, it returns at
  once. The window must always be free to answer the user.

**When the window cannot keep up.** At full speed the computer makes far more movements than an eye or a window can follow. The events would
fill all the memory. So the queue of events has a limit, 10000. When it is full, the oldest event that may be lost is thrown away. The others are never thrown
away, even if there are more of them than the limit:

![The queue is full. The first new event pushes out the oldest Text. For the next one the oldest is Status, which must stay, so the Movement after it is forgotten](../images/architecture/queue.svg)

The simulator never waits for the window, and nothing important disappears: the buttons depend on `StatusEvent`, so it always arrives.

The queue counts what it has thrown away. When the GUI sees that something was lost, it writes in the log "... 48210 events were too fast to be
shown ..." (the number is an example) and sends `SendStateCommand`. The answer brings all the values, so the picture is right again.

The queue of commands has no limit. A person cannot press buttons so fast, and the simulator takes the commands even while it waits between two
movements.

**The end.** When the window is closed, `Simulator` closes the queue of commands. This wakes its thread, wherever it sleeps, and the thread
ends.

---

## 4. The GUI

The GUI is the window, written with the library Qt 6. It has two tasks: to show what happens in the computer, and to pass on what the user
wants. It decides nothing about the computer itself.

![RunController sends commands to the channel and takes events from it. MainWindow, with its five parts ControlPanel, EditorPanel, ComputerView, LogView and HelpPanel, tells RunController by signals what the user did, and gets from it by signals what has happened](../images/architecture/gui.svg)

| Class | What it does |
|---|---|
| `RunController` | the end of the channel in the GUI: turns clicks into commands, and events into signals |
| `MainWindow` | creates the parts of the window, puts them in their places and connects them |
| `ControlPanel` | the buttons of a run, the delay, the number of ticks, Clear Memory |
| `EditorPanel` | the text of the program and the messages of the compiler |
| `ComputerView` | the picture of the computer |
| `LogView` | the log |
| `HelpPanel` | the pages of Help, and "Why does it hold this value?" |

`RunController` is not a part of the window: it cannot be seen. All five parts talk to the simulator only through it, and none of them knows about the
others.

### 4.1 How a program with Qt works

Three ideas of Qt are enough to read this code.

**1. The program waits, and Qt calls it.** A console program goes from the first line to the last. A window has no such order: nobody knows what
the user will press next. So `main()` creates everything, and its last line is `return app.exec();`. This is a loop that
works until the window is closed. It sleeps until something happens, calls the function for it, and waits again:

![app.exec() gets a click from the mouse, "time is up" from QTimer and "please draw" from update(), and calls RunController::run(), takeEvents() or paintEvent()](../images/architecture/event-loop.svg)

All these functions work in one thread, one after another. While one of them works, the window answers nothing. So each of them must be short, and
this is why the computer works in another thread.

(Qt calls such happenings events too. They are not the events of our channel.)

**2. Signals and slots.** A button does not know what must be done when it is clicked. It only announces: "I was clicked". This is a **signal**. Somebody
else decides whom to call, with `connect`:

```cpp
connect(m_control, &ControlPanel::pauseClicked, &controller, &RunController::pause);
//      who tells   what it tells                 who listens   which function to call
```

From now on, whenever `ControlPanel` says `emit pauseClicked()`, Qt calls `controller.pause()`. The function that is called is a **slot**. One signal
may have several listeners, or none. It is the same idea as `Notifier` and its observers in the core, but here it is made by Qt.

A signal is only declared in the class, under the word `signals:`. Its body is written by a program of Qt, `moc`, during the build. For this the class has the
word `Q_OBJECT`.

**3. The parent deletes its children.** The code of the window has many `new` and not a single `delete`. Every part of a window has a parent, the
part in which it stands, and Qt deletes the children together with the parent. That is why `MainWindow` keeps simple pointers to its parts.
`MainWindow` itself and `RunController` are ordinary variables in `main()`.

### 4.2 RunController: between the window and the channel

**From the window to the core.** For almost every wish of the user there is a short function that puts a command into the queue and returns at once:

```cpp
void RunController::pause()
{
  send<PauseCommand>();
}
```

This is the way of a click on Forward next to Tick, from the button to the channel:

![QPushButton sends the signal clicked() to ControlPanel, ControlPanel sends the signal forwardClicked(TICK) to RunController, and RunController puts ForwardCommand into the channel with push()](../images/architecture/click.svg)

**From the core to the window.** Every 16 milliseconds the timer calls `takeEvents()`. It takes all the events, and for each of them calls the function
`show()` for this kind of event. There are ten, one for every kind. If a new kind appears and has no `show()`, the program does
not compile, so it cannot be forgotten. Most of them send a signal, for example:

| Event | Signal | Who listens |
|---|---|---|
| `TickStarted` | `tickStarted` | `ComputerView` lights the square of the tick, `ControlPanel` shows the number of ticks |
| `MovementEvent` | `moved` | `ComputerView` shows the new value, `HelpPanel` asks "why?" again if its page is about this element |
| `StatusEvent` | `statusChanged` | `ControlPanel` enables the buttons that make sense now, and others |
| `StateEvent` | `stateReceived` | `ComputerView`, `HelpPanel` and `ControlPanel` replace all their values |
| `TicksCancelled` | `ticksCancelled` | `LogView` removes the lines of these ticks |

Notice that the buttons do not change when they are clicked. After Run the controller sends the command, the simulator starts and answers with `StatusEvent`, and
only then Run becomes grey and Pause can be pressed. So the window always shows what really is, not what was asked for.

**What else it does:**

- **It compiles.** `compile()` calls the compiler. If there are mistakes, it returns them and the old program stays. If there are none, it sends
  `LoadCommand` with the program.
- **It remembers the program.** New Run needs the same program again, so a copy of it stays here. If the user changed something by hand before the start or after the end, the next
  run must begin with it too, so these changes are remembered as well.
- **It checks what is written by hand.** If the text for a cell or the number for a port is wrong, no command is sent, and the reason appears at the bottom of the picture.

### 4.3 MainWindow: the frame

`MainWindow` does little itself. Its constructor makes the whole window, step by step:

1. `createEditor()`, `createCentre()` and `createHelp()` create the five parts and put them in their places;
2. `createMenu()` makes the menu;
3. `connectController()` connects the parts with `RunController`;
4. at the end the example program is put into the editor and compiled, so Run works at once.

![The places in the window: the menu on top, then from left to right EditorPanel, ControlPanel, ComputerView with LogView under it, and HelpPanel](../images/architecture/window-parts.svg)

- **`QDockWidget`** holds the editor and Help. Qt itself lets the user move, hide or take out such a panel.
- **Layouts** (`QHBoxLayout`, `QVBoxLayout` and others) put parts side by side or one under another. The code does not say at
  which point a button stands. It says the order, and the layout counts the places again when the size of the window changes.
- **`QSplitter`** stands between the computer and the log: its border can be moved with the mouse.

**If you want to understand the GUI, begin with `connectController()`.** It is a list of `connect` lines in two groups, "from the window to the
simulator" and "from the simulator to the window", and most of what happens in the window can be found there.

### 4.4 ComputerView: the picture of the computer

Qt has no ready part "a computer with registers", so this class draws it itself. The registers, flags, ports and buses are not buttons or fields. They are
rectangles with text.

**What it remembers.** The list `m_cells` has one `Cell` for each rectangle: the name of the element ("Register A"), where it stands, its value as text, its bits, and
its light: none, blue for the source or red for the target. (IR has three rectangles: the command, the mode and the address.)
These are copies that came with the events. The real registers are in the other thread, and nobody here can touch them.

**How it draws.** When a value comes to an element, nothing is drawn at once:

![showMovement() writes the new value and the red light into m_cells and calls update(). Qt decides when to draw and calls paintEvent(), which reads m_cells and draws everything from the beginning](../images/architecture/paint.svg)

1. `showMovement()` puts out the old lights, writes the new value and the new lights into `m_cells`;
2. it calls `update()`, which tells Qt: "the picture is old";
3. when Qt is ready, it calls `paintEvent()`;
4. `paintEvent()` draws the whole picture again from what is in `m_cells`.

If one `takeEvents()` brings a hundred movements, `update()` is called a hundred times, but Qt draws the picture only once, after all of them. And there is only one place that
draws, so the picture cannot differ from the data.

**Any size of the window.** All places are written for a drawing of 1253 × 690 points. `toWidget()` turns them into the real size of the
window at the moment.

**The memory** is not drawn by hand, it is a table of Qt, `QTableView`. The table holds no data. It asks another object, `MemoryModel`, "what is in row 100?",
and only for the rows that can be seen now. So a memory of 32768 cells is shown as fast as a memory of a hundred. Qt calls this Model/View. The 256 bits of INT are
shown by the same class.

**Changing by hand.** Double-click a cell of the memory and write a new value. `MemoryModel` does not change it. It sends the signal `edited`, `ComputerView` passes it on
as `cellEdited`, and `RunController` sends the command. The new value appears only when the event `ChangedByHand` comes back from the core.

### 4.5 The other parts

- **`ControlPanel`** holds the buttons. `setStatus()` decides which of them can be pressed: for example, Pause only during a run, and Back only in a pause or after the end.
- **`EditorPanel`** holds the text. It marks the wrong lines red, opens and saves files, and warns that a changed program is not loaded yet. `SyntaxHighlighter` colors
  the words. It has no list of instructions of its own: it asks the table of the core, `InstructionTable`.
- **`LogView`** remembers the tick of every line. So when ticks are cancelled by a step back, it knows which lines to remove.
- **`HelpPanel`** shows the pages of Help, which are inside the program itself. Above a page about a register it shows the value of the register now, and why it is so. The
  answer comes from the core: the panel asks with a signal, `RunController` sends `SendOriginCommand`, and `OriginEvent` brings the answer.
- **Small helpers:** `SwitchButton` (the lever Text / Bits), `HelpTopics` (which page of Help belongs to which element) and `SaveFile` (the dialog
  that saves a program or a report).

---

## 5. All together: one tick

Now all three parts at once. We follow one click from the button down to the register and back to the screen.

The example program that is in the window at the start begins with `100 LDA 0 98`. Two ticks of it are done, t0 and t1, and the run is
paused. The instruction is already in MBR. You press **Forward** next to **Tick**, and t2 must come. In this tick there is exactly
one movement: the instruction goes from MBR to IR.

![Twelve steps. ControlPanel sends forwardClicked to RunController, which puts a command into the Channel. Simulator takes it and calls tick() of ProgramRunning, which calls tick() of ControlUnit. ControlUnit tells Simulator what is going to move, and changes the value in Computer. The changed register tells Simulator, which puts events into the Channel. RunController takes them and sends the signal moved to ComputerView, which draws the picture again](../images/architecture/one-tick.svg)

**Down, from the button to the simulator**

1. `ControlPanel` knows that this button means a tick and sends the signal `forwardClicked(TICK)`.
2. `RunController` puts `ForwardCommand` into the queue of commands and returns. The window is free again.
3. The thread of `Simulator` was asleep in `waitPop()`. The command wakes it, and `execute()` calls `forward()` of `Simulator`. It sets
   the goal, go on to the end of the tick, and sends the first event: running.

**In the core**

4. `Simulator` takes a snapshot, to be able to go back later, and calls `tick()` of `ProgramRunning`.
5. `ProgramRunning` passes the tick on to `ControlUnit`.
6. `ControlUnit` sees that this is Fetch, t2. Before it moves anything, it tells the observers: the text `Copy command 'LDA 0 98' from register 'MBR' to
   register 'IR'`, and then from where and to where. In `onTransfer()` `Simulator` could wait, but this is the first movement after a pause, so it goes on at
   once.
7. `ControlUnit` writes the value into IR. **This is the moment when the simulated computer changes.** All the rest is orders before it and news after it.
8. IR itself tells the observers that it has changed.

(In steps 6 and 8 the news goes through `Notifier`. It is not in the picture, to keep it simple.)

**Back, from the simulator to the screen**

9. `Simulator` puts the other events into the queue. The tick is over, the goal is reached, and its thread falls asleep again in `waitPop()`.
10. At most about 16 milliseconds later the timer of the window calls `takeEvents()`, and `RunController` takes everything that has come.
11. For each event it calls `show()`, and this sends a signal to the parts of the window. For the movement it is `moved`.
12. `ComputerView` writes the new value and the lights into its cells and asks for a new picture. Qt calls `paintEvent()`, and you see it.

### What has come through the channel

One command went down, and six events came back, in this order:

| Event | What you see in the window |
|---|---|
| `StatusEvent`: running | Pause can be pressed, Forward cannot |
| `TickStarted`: Fetch, t2, tick 3 | the square t2 is green, "Ticks: 3" |
| `TextEvent`: `Copy command 'LDA 0 98'...` | a new line in the log |
| `MovementEvent`: from MBR to IR | MBR is blue, IR is red and shows LDA, 0, 98, the text is at the bottom of the picture |
| `TickEnded`: 1 movement | nothing. If there were no movements, "Nothing to do in this tick" would appear |
| `StatusEvent`: paused | Forward and Back can be pressed again |

They usually come so close to each other that you do not see the change of the buttons.

### The other buttons go the same way

- **Forward next to Movement:** the same, but the goal is reached after one movement. If the tick has more of them, `Simulator` waits for a
  command in the middle of the tick, at step 6 of the next movement.
- **Forward next to Command:** the thread performs ticks one after another until the instruction ends. Steps 4 to 9 are repeated, and
  before every movement except the first `Simulator` waits at step 6 until the delay has passed.
- **Run:** the same, but until the end of the program. The window takes the events while the run goes on.
- **Back:** at step 4 there is no new tick. `Simulator` restores a snapshot and sends `TicksCancelled` and `StateEvent`. Then it performs one
  tick again, or a part of it, and its events go to the window in the usual way. (At the very beginning of the program there is no tick to
  perform, and `StateEvent` alone is enough.)

So there is one road for everything. Whoever knows it knows where to look for any part of the program.

---

## 6. Why it is built this way

The parts above explain their own decisions. Here are the main ones together, with what was gained and what it costs.

| Decision | What it gives | What it costs |
|---|---|---|
| The computer works in a thread of its own | the window never freezes, and full speed is really full | everything must go through the channel, and an answer does not come at once |
| The threads share only messages, not data | no lock is needed around the registers, and nobody can read a value that is half changed | values are copied into the events |
| When the window is too slow, events are thrown away | the simulator never waits, and the memory does not fill up | at full speed the log has gaps, and the window says so |
| To go back: a snapshot and one tick performed again | one way for all the instructions, and nothing special for a new one | memory for up to 10000 snapshots |
| A class for every instruction | the instructions do not touch each other | 20 small classes |
| The ALU counts bit by bit | the program does what it teaches | slower than `a + b` |
| The core is standard C++17, without Qt | it is built on Linux and Windows, and tested without a window | text and numbers are converted to the types of Qt at the border |

**Program to an interface, not to an implementation.** This rule from the book *Design Patterns* stands behind many of these decisions. A class should
know what its neighbor can do, not who the neighbor is:

- `ControlUnit` calls `t0()`, `t1()`, `t2()` of `PerformAssemblerCommand` and does not know whether it is `LDA` or `ADD`;
- the core tells its news to `ISimulatorObserver` and does not know whether it is a console, a file, the simulator or a test;
- a command from the window works with `ICommandTarget` and does not know the class `Simulator`;
- `ProgramRunning` passes its calls to `RunState` and does not ask which state it is.

---

## 7. Design patterns

| Pattern | Where | What for |
|---|---|---|
| **Command** | `Command` and its 9 classes in `Simulator/Commands.h` | a wish of the user becomes an object. It is created in one thread, waits in a queue, and is performed in another |
| **Observer** | `Notifier` and `ISimulatorObserver` in the core. The signals and slots of Qt in the window are the same idea | those who tell the news do not know who listens |
| **Strategy** | `PerformAssemblerCommand` and its classes | `ControlUnit` performs every instruction in the same way, and the object decides what is done on t0, t1 and t2 |
| **Flyweight** | the objects of the same classes | they hold no data, so one object serves all the instructions of its kind |
| **State** | `RunState`: `StoppedState`, `RunningState`, `PausedState` | the same function does different things at different moments, without an `if` in each |
| **Memento** | `ProgramRunning::Memento`, kept by `History` | the state can be saved and returned, and the one who keeps it cannot look inside |
| **Producer–consumer** | `ThreadSafeQueue`, in both directions of `Channel` | two threads work each at its own speed |
| **Dependency injection** | both `main()` functions, and `ProgramRunning`, `Simulator`, `RunController` | a class does not create what it only uses. It receives it from outside, so a test can give it something else |
| **Model/View** | `MemoryModel` and `QTableView`, from Qt | the table shows 32768 cells but asks only for those that can be seen |

(Producer–consumer, dependency injection and Model/View are well-known ways to build programs, but they are not from the book *Design Patterns*.)

**There are no singletons.** The parts of a computer belong to the object `Computer`, so a program can have several computers at once.
One of the tests runs two.

---

## 8. Tests

The tests are one console program, `pemic_tests`. It needs neither Qt nor any other library: the whole "framework" is one macro, `CHECK`.

| File in `tests` | What it checks |
|---|---|
| `test_reference.cpp` | **the most important one.** Nine programs with all 20 instructions. The log, the registers, the flags and all 32768 cells are compared with the results of the C# version of 2009. The accepted differences in wording are listed in the test |
| `test_word.cpp` | the word of 24 bits, and the opcodes as they are in the book |
| `test_commands.cpp` | the instructions one by one, with the values where it is easy to make a mistake |
| `test_ticks.cpp` | what changes on every tick |
| `test_running.cpp` | whole programs, two computers at once |
| `test_errors.cpp` | mistakes that were found and fixed, so that they do not come back |
| `test_queue.cpp` | the queue between two threads |
| `test_simulator.cpp` | the simulator in its own thread: commands, events, changes by hand |
| `test_history.cpp` | steps back: after each the computer must be exactly as it was |
| `test_origin.cpp` | the answers to "Why does it hold this value?" |
| `test_help.cpp` | the programs from Help and from the Beginner's Guide are really performed, so the examples cannot become wrong |

**A test instead of the window.** The simulator does not know who stands at the other end of the channel. In the window it is `RunController`, and in the tests it is a small
class `Remote`: it puts commands into the same queue and looks at the events that come back. So most of what the buttons do is tested without a
window. The window itself has no automatic tests, it is checked by hand.

---

## 9. How to build it

**With CMake, on Linux or Windows.** This builds the core, the console program and the tests:

```
cmake -B build
cmake --build build --config Debug
ctest --test-dir build --build-config Debug --output-on-failure
```

**With Visual Studio 2026.** Open `PEMIC Simulator Logic.sln`. It has the console program and the tests, without the window.

**The window** needs Qt 6 (Widgets) and is off by default:

```
cmake -B build/gui -DPEMIC_GUI=ON -DCMAKE_PREFIX_PATH=<path to Qt 6>
cmake --build build/gui --config Release --target pemic_gui
```

On Windows a static Qt is expected, for example `qtbase` from vcpkg with the triplet `x64-windows-static`. The result is one `.exe` file without DLLs.
So far the window has been built and tried only on Windows.

**After every push** GitHub Actions builds the core and runs all the tests five times:

| Build | What it can find |
|---|---|
| Linux, GCC | code that only one compiler accepts |
| Linux, Clang | the same |
| Windows, MSVC | the same |
| Linux with AddressSanitizer and UndefinedBehaviorSanitizer | wrong use of memory, leaks, undefined behavior |
| Linux with ThreadSanitizer | two threads that touch the same data without a lock |

---

## 10. How to add something of your own

### A new observer

Suppose you want to know how many times a program writes to the memory. The core already tells about every change, one only has to listen:

```cpp
class WriteCounter : public ISimulatorObserver
{
public:
  int count = 0;

  void onStep(const std::string&) override {}

  void onElementChanged(const ComputerLogicElement &element) override
  {
    if (element.getElementType() == ElementType::MEM_CELL)
      ++count;
  }
};
```

Add it before the run, and nothing in the core has to be changed:

```cpp
ProgramRunning pr(computer, Compiler::getCompiledProgram(text));
pr.loadProgToMemory();     // loading writes to the memory too, so we listen after it

WriteCounter counter;
pr.addObserver(counter);
pr.run();
```

### A new instruction

Suppose PEMIC needs `XOR`. It is not in the book, so this is only an exercise. It works like `AND` and `OR`:

1. **The opcode.** In `Word.h` add to `Opcode` a number that is free: `XOR = 0x14`.
2. **The table.** One line in `InstructionTable.cpp`. Now the compiler, the log and the colors of the editor know the new word:

   `{ Opcode::XOR, "XOR", OperandFormat::MODE_AND_ADDRESS }`
3. **The class.** `PerformAssemblerCommandXOR`, derived from `PerformAssemblerCommandALU`. It is empty: t0, t1 and t2 are already
   written above it. Add its object to the dictionary in `PerformAssemblerCommand::get()`.
4. **The calculation.** `operationXOR()` in `DataOperation`, the same as `operationOR()` but with `^`, and one line in the `switch` of
   `ControlUnit::performALUOperation()`.
5. **The explanation.** In `Origin.cpp`, `explainFlag()` says why a flag is 0 or 1. There `XOR` must stand next to `AND` and `OR`.
6. **The test**, in `test_commands.cpp`:

```cpp
Run run("100\n4\n98 12\n99 10\n100 LDA 98\n101 XOR 99");
CHECK(run.computer.m_RegA.getValueText() == "6");
```

Pause, steps, going back and the lights in the window need nothing: they work with movements and do not know the instructions.

An instruction that is not of the ALU skips steps 4 and 5 (only the jumps have their own explanation in `Origin.cpp`). Its class says itself what to do on t0, t1 and t2, like `LDA` in [2.5](#25-command-classes-what-an-instruction-does).

**The tests remind you of the rest.** After these steps some of them fail: `test_word.cpp` knows only the 20 opcodes of the book, and `test_help.cpp` wants a page of
Help, `command-xor.html`, a link to it in the contents, and the new number of instructions.

(Both examples were tried on a copy of the project.)

---

## Appendix. Details of the simulated computer

The Beginner's Guide leaves these out, but a programmer who reads the code will meet them.

**What is done on every tick:**

| | Fetch (E = 0, F = 1) | Execute (E = 1, F = 0), here `ADD 99` | Interrupt (E = 0, F = 0) |
|---|---|---|---|
| t0 | MAR ← PC | MAR ← the address from IR | ICODE ← INT, MAR ← 256, MBR ← PC |
| t1 | MBR ← memory, PC ← PC + 1 | MBR ← memory | memory ← MBR, M ← 1, the bit of INT ← 0 |
| t2 | IR ← MBR | A ← A + MBR, the flags | MAR ← ICODE, MBR ← memory |
| t3 | E ← 1, F ← 0 | E ← 0, and F ← 1 if no interrupt must start | PC ← MBR, F ← 1 |

**Interrupts differ from the book.** The first two cycles are divided into ticks as in the book, the interrupt cycle is not. In the book the cells 0–255 hold `JMP` instructions, and PC receives ICODE itself. Here,
as in the C# version, they hold the addresses of the procedures, so t2 and t3 read the address from the memory.

**Copying to a wider register.** `IN`, `OUT`, `STX` and `STSW` copy 8, 15 or 5 bits to a register of 24 bits. The other bits become 0, as in the C#
version.
