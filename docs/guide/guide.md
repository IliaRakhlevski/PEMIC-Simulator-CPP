# Learn PEMIC step by step

This textbook is for a person who knows a little programming and has never looked inside a computer. You will learn how a
computer is built and what language it understands, run a program, watch every number travel inside the machine, and
then write programs of your own.

**[Download this textbook as PDF](guide.pdf)** to read it offline.

**[Part 1. The computer](#part-1-the-computer)**

- [1.1 What is PEMIC?](#11-what-is-pemic)
- [1.2 The whole machine](#12-the-whole-machine)
- [1.3 The memory](#13-the-memory)
- [1.4 The buses](#14-the-buses)
- [1.5 The registers](#15-the-registers)
- [1.6 The ALU](#16-the-alu)
- [1.7 The flags](#17-the-flags)
- [1.8 How a command is performed](#18-how-a-command-is-performed)

**[Part 2. The language](#part-2-the-language)**

- [2.1 What a program looks like](#21-what-a-program-looks-like)
- [2.2 How to write a line](#22-how-to-write-a-line)
- [2.3 All the commands in groups](#23-all-the-commands-in-groups)
- [2.4 Move numbers](#24-move-numbers): `LDA` `STA` `LDX` `STX`
- [2.5 Calculate](#25-calculate): `ADD` `SUB` `SHL` `AND` `OR`
- [2.6 Compare and jump](#26-compare-and-jump): `CMP` `JMP` `JE` `JG` `JL`
- [2.7 Work with ports](#27-work-with-ports): `IN` `OUT`
- [2.8 Stop](#28-stop): `HLT`
- [2.9 Serve an interrupt](#29-serve-an-interrupt): `IRET` `STSW` `LDSW`

**[Part 3. The simulator](#part-3-the-simulator)**

- [3.1 Install it](#31-install-it)
- [3.2 The window](#32-the-window)
- [3.3 The buttons](#33-the-buttons)

**[Part 4. Run a program](#part-4-run-a-program)**

- [4.1 Your first program](#41-your-first-program)
- [4.2 Look inside](#42-look-inside)

**[Part 5. Write your own programs](#part-5-write-your-own-programs)**

- [5.1 A calculation](#51-a-calculation)
- [5.2 When something is wrong](#52-when-something-is-wrong)
- [5.3 Make a decision](#53-make-a-decision)
- [5.4 Repeat: a loop](#54-repeat-a-loop)
- [5.5 Many numbers: an array](#55-many-numbers-an-array)
- [5.6 Talk to the outside world: ports](#56-talk-to-the-outside-world-ports)
- [5.7 Something urgent: interrupts](#57-something-urgent-interrupts)

> Do you want to try first and read later? Go to [Part 3](#part-3-the-simulator), then to [4.1](#41-your-first-program), and
> come back here when you want to know why it works.

---

## Part 1. The computer

### 1.1 What is PEMIC?

**PEMIC** is short for **PE**dagogical **M**odel of **I**nstruction **C**omputer: a model of a computer made for teaching.

It is not an invention of this program. The computer, its commands and its language are described in a university textbook:

> Dr. Arie Pikaz, *Computer Organization and Programming* (ארגון המחשב ותכנותו, in Hebrew), The Open University of Israel,
> 1999. Volume 1, chapter 3, pages 75–179.

In the book the computer is on paper. The simulator lets you see it work.

Why not learn from a real processor? It has billions of parts and does billions of steps in a second, so nobody can follow
it. PEMIC has a few registers and only 20 commands, and you can see all of it. But the main idea is the same as in most
computers.

### 1.2 The whole machine

<img src="../../app/help/pictures/computer.png" width="600" alt="Three parts: I/O with four ports, the CPU with registers and the ALU, and the memory with commands and numbers. Buses connect them">

Think of a cook in a kitchen:

| Part | In the kitchen | In the computer |
|---|---|---|
| **Memory** | numbered shelves: the recipe is on some of them, the food on others | numbered cells: commands are in some of them, numbers in others |
| **CPU** | the cook, who reads the recipe line by line and does what it says | takes the commands one by one and performs them |
| **Registers** | the cook's hands: they hold only what is needed now | a few places inside the CPU, each for one value |
| **ALU** | the knife and the mixer | the part of the CPU that calculates |
| **Buses** | the way between the shelves and the table | the wires that carry values between the parts |
| **I/O ports** | the window where orders come in and dishes go out | the connection with the outside world |

The most important thing: **the program and its numbers are in the same memory.** To give the computer another job, you
only put another program there. This is called the **von Neumann architecture**, after John von Neumann, who described it
in 1945. Most computers are still built on this idea.

### 1.3 The memory

<img src="../images/guide/memory.png" width="540" alt="The memory: every cell has an address and holds a number, a command or nothing">

The memory has 32768 cells. Every cell has a number, its **address**, from 0 to 32767. In a cell there is one value: a
number or a command.

Everything in a computer is made of **bits**. A bit is the smallest piece of information: 0 or 1. A cell has 24 bits, which is
enough for a number from -8388608 to 8388607, or for one command:

<img src="../../app/help/pictures/command-bits.png" width="600" alt="LDA 0 98 in bits: 8 bits for the command, 1 bit for the mode, 15 bits for the address">

The memory itself does not know what is in a cell. For it both are just 24 bits.

#### A reminder: how bits make a number

Every place in a row of bits has its own value: 1, 2, 4, 8 and so on, from right to left. Each is 2 times greater than the one
before. Add the values of the places where the bit is 1:

| 8 | 4 | 2 | 1 | The number |
|---|---|---|---|---|
| 0 | 1 | 0 | 1 | 4 + 1 = 5 |
| 1 | 1 | 0 | 0 | 8 + 4 = 12 |
| 1 | 1 | 1 | 1 | 8 + 4 + 2 + 1 = 15 |

The leftmost of the 24 bits is for the sign: if it is 1, the number is negative. So a long row of ones on the left means a small
negative number: -1 is 24 ones, and -15 is 20 ones and then 0001.

### 1.4 The buses

The CPU cannot look into the memory. It can only send a question over the wires and wait for the answer. The wires that carry
one value together are called a **bus**. There are three of them:

| Bus | Size | What it says |
|---|---|---|
| **Address** | 15 bits | which cell |
| **Read/Write** | 1 bit | 1: give me the value, 0: take this value |
| **Data** | 24 bits | the value itself |

<img src="../../app/help/pictures/buses.png" width="600" alt="To read cell 98 the CPU sends the address 98 and 1, and the memory answers with 2000. To write, the CPU sends the address, 0 and the data">

Three more buses lead to the ports. There the address is the number of a port, and only the lowest 8 bits of the data bus are
used.

### 1.5 The registers

A register is a place for one value inside the CPU. There are only a few, and each has its own job.

<img src="../images/guide/registers.png" width="460" alt="The CPU with six numbered registers">

| | Register | Size | What it is for |
|---|---|---|---|
| **1** | **PC**, Program Counter | 15 bits | **Where the next command is.** After every command that is taken from the memory PC grows by 1, and this is why the commands are performed one after another |
| **2** | **IR**, Instruction Register | 24 bits | **The command that is performed now.** A command takes several steps, and all this time the CPU must remember what it is doing |
| **3** | **MAR**, Memory Address Register | 15 bits | **The address the CPU asks for.** Every address first comes here, and from here it goes to the address bus |
| **4** | **MBR**, Memory Buffer Register | 24 bits | **The gate of the CPU.** Every value that comes from the memory or goes to it passes here |
| **5** | **A**, the accumulator | 24 bits | **The number the CPU is working with.** The CPU cannot add two numbers inside the memory: it takes one of them here, and the result comes here too |
| **6** | **X**, the index register | 15 bits | **A number that is added to an address.** With it one command can work with many cells, one after another |

In our kitchen PC is the cook's finger on the *next* line of the recipe, and IR is the line that is being cooked *now*.

IR is shown in three pieces, the same three that you saw in the bits of a command:

- **Command:** what to do, for example `ADD`.
- **Mode:** 0 means "take the address as it is", 1 means "add X to it".
- **Address:** where the number is.

In the picture the command `ADD 0 99` is being performed: *add the number from cell 99 to A*. PC already shows the next command,
103.

A program works only with **A** and **X**. The CPU uses the others by itself. Two more registers, **INT** and **ICODE**, are for
[interrupts](#57-something-urgent-interrupts).

### 1.6 The ALU

**ALU** is short for Arithmetic Logic Unit. It is the calculator of the computer. The rest of the CPU only moves values from
place to place, and a new number can be made only here.

<img src="../../app/help/pictures/alu.png" width="600" alt="A = 2000 and MBR = 1000 go into the ALU, ADD makes Result = 3000 and the flags S, C, Z, O">

It has three registers of its own, 24 bits each:

| Register | What it is for |
|---|---|
| **A** | the first number, a copy of register A |
| **MBR** | the second number, a copy of register MBR |
| **Result** | what the ALU has calculated |

**Why does it need copies?** The numbers stay in their places in the CPU, and the ALU works with its own. The new number
appears in **Result**, and only then goes to register A. So it is possible to calculate and *not* change A: this is how two
numbers are compared.

In the window the ALU always shows bits, because it works with them.

### 1.7 The flags

A flag is one bit that says **yes** (1) or **no** (0).

<img src="../images/guide/flags.png" width="320" alt="The flags: E and F above, M, Z, O, C and S below">

**1. What the last calculation was like.** The ALU changes four of them after every calculation:

| Flag | 1 means |
|---|---|
| **Z**, Zero | the result is 0 |
| **S**, Sign | the result is negative |
| **C**, Carry | a bit went out of the register on the left, or a subtraction had to borrow one |
| **O**, Overflow | the exact result does not fit into 24 bits |

A program makes its decisions with them. So a cook tastes the soup and remembers only "enough salt" or "not enough": what to do
next depends on this.

The fifth, **M**, does not belong to calculations: 1 means that an interrupt is being
served.

**2. What the CPU is doing now.** This is for the CPU itself, a program cannot change it:

| E | F | |
|---|---|---|
| 0 | 1 | **FETCH**: a command is being taken from the memory |
| 1 | 0 | **EXECUTE**: the command is being performed |
| 0 | 0 | **INTERRUPT**: the CPU is going to an interrupt procedure |
| 1 | 1 | not used, there is no such cycle |

The flags change one by one, so in the middle of the last tick of a cycle you can see a pair that does not fit. For example, at the
end of FETCH E is already 1 and F is not yet 0: for a moment both are 1. Look at them when the tick is over.

### 1.8 How a command is performed

Now all the parts together. The CPU does the same two things again and again: it takes a command (FETCH) and performs it
(EXECUTE). Each of them is called a **cycle**.

<img src="../../app/help/pictures/cycles.png" width="600" alt="FETCH and EXECUTE follow one another. If an interrupt waits, the INTERRUPT cycle comes between them">

A computer has a clock, and at every **tick** of it something is done. A cycle has four ticks: t0, t1, t2, t3. So one command
takes **8 ticks: 4 to fetch it and 4 to execute it.** This is `ADD 99` from cell 102:

| | FETCH: take the command | EXECUTE: add the number |
|---|---|---|
| **t0** | the address 102 goes from PC to MAR | the address 99 goes from IR to MAR |
| **t1** | the command comes over the buses to MBR, PC becomes 103 | the number 1000 comes over the buses to MBR |
| **t2** | the command goes from MBR to IR | the ALU adds, the flags change, the result goes to A |
| **t3** | E = 1, F = 0: now execute | E = 0, F = 1: now fetch the next one |

Do not try to remember this. In [4.2](#42-look-inside) you will see every line of this table with your own eyes.

---

## Part 2. The language

The CPU understands only bits. To write 24 zeros and ones for every command would be hard, so every command has a short
name: `LDA` instead of `00001010`. This language is called **assembly language**, and the program that turns it into bits is
the **compiler**.

In other languages one line can do a lot. Here every command does **one small thing**: takes a number, adds a number, jumps to
another place. Everything else is made of them.

### 2.1 What a program looks like

```
; Adds two numbers
101
5
98  2000
99  1000
101 LDA 98
102 ADD 99
103 STA 100
```

1. **The address of the first command.** The program begins in cell 101.
2. **The number of lines that follow.** Here 5.
3. **The lines.** What they mean is in [2.2](#22-how-to-write-a-line).

A line that begins with `;` is a **comment**. It is only for people, and it is not counted. A comment needs a line of its own,
it cannot stand after a command. Empty lines are not counted either.

### 2.2 How to write a line

Every line fills one cell of the memory. First comes the address of the cell, then what to put into it:

| The line | What it is | What it means |
|---|---|---|
| `98 2000` | address, number | put the number 2000 into cell 98 |
| `101 SHL` | address, command | put the command `SHL` into cell 101 |
| `102 ADD 99` | address, command, parameter | put the command `ADD` with the parameter 99 into cell 102 |

You choose the addresses yourself, but

- the commands must stand one after another: after cell 101 the CPU goes to 102, then to 103;
- keep the numbers away from the commands, so that the program does not walk into them.

#### The parameter

The **parameter** says what the command works with. It stands after the name:

| The command | The parameter | Which commands |
|---|---|---|
| `ADD 99` | 99, the address of a cell | most of them |
| `IN 0` | 0, the number of a port, 0 to 3 | `IN` `OUT` |
| `HLT` | none | `HLT` `SHL` `IRET` |

The most common mistake of a beginner: `ADD 99` does **not** add the number 99. It adds the number that is **in cell 99**.

#### The mode

In many commands one more number can stand before the parameter, the **mode**. The whole line is then *address, command, mode,
parameter*:

| | |
|---|---|
| `LDA 98` | take the number from cell 98 |
| `LDA 0 98` | the same. 0 means: the address is taken as it is |
| `LDA 1 98` | 1 means: **add X to the address**. If X is 5, this is cell 98 + 5 = 103 |

The simulator shows the mode of such commands, so `LDA 98` in the memory looks like `LDA 0 98`.

Mode 1 can be used in all the commands that work with a number in a cell: `LDA` `STA` `LDX` `STX` `ADD` `SUB` `CMP` `AND` `OR`
`STSW` `LDSW`. You need it only for [arrays](#55-many-numbers-an-array).

### 2.3 All the commands in groups

| Group | Commands |
|---|---|
| [2.4 Move numbers](#24-move-numbers) | [`LDA`](#lda-take-a-number-to-a) [`STA`](#sta-put-a-into-the-memory) [`LDX`](#ldx-take-a-number-to-x) [`STX`](#stx-put-x-into-the-memory) |
| [2.5 Calculate](#25-calculate) | [`ADD`](#add-add-a-number-to-a) [`SUB`](#sub-subtract-a-number-from-a) [`SHL`](#shl-multiply-a-by-2) [`AND`](#and-keep-only-some-bits) [`OR`](#or-set-some-bits-to-1) |
| [2.6 Compare and jump](#26-compare-and-jump) | [`CMP`](#cmp-compare-a-with-a-number) [`JMP`](#jmp-jump-always) [`JE`](#je-jump-if-equal) [`JG`](#jg-jump-if-greater) [`JL`](#jl-jump-if-less) |
| [2.7 Work with ports](#27-work-with-ports) | [`IN`](#in-take-a-number-from-a-port) [`OUT`](#out-put-a-into-a-port) |
| [2.8 Stop](#28-stop) | [`HLT`](#hlt-stop-the-computer) |
| [2.9 Serve an interrupt](#29-serve-an-interrupt) | [`IRET`](#iret-return-from-an-interrupt) [`STSW`](#stsw-save-the-flags) [`LDSW`](#ldsw-return-the-flags) |

You do not have to remember them all. For the first program three are enough: `LDA`, `ADD` and `STA`.

Every command is described in the same order: what it does, when you need it, a small example and what to be careful about.
The table at the end shows what was **before** the command and what is **after** it. Only the important things are written there.

The examples show only the lines of a program, and the commands in them begin with the first address that has a command. If you
want to run one, write two more numbers above it: this address and the number of lines.

### 2.4 Move numbers

The numbers live in the memory, but the CPU works with them in its registers. These four commands carry numbers there and back.
All of them **copy**: the number also stays where it was.

#### LDA: take a number to A

**What it does.** *Load A.* `LDA 90` takes the number from cell 90 and puts it into register A. The cell does not change.

**When you need it.** Almost always at the beginning. The CPU calculates only with A, so the first number must come there.

**Example.** Take one number, then another:

```
90 5
91 8

100 LDA 90
101 LDA 91
```

After the first command A is 5, after the second it is 8.

**Result:** `A = 8`, `cell 90 = 5`

**Be careful.** There is only one A. A new number erases the old one: here the 5 is no longer in A, only in cell 90.

| Example | Before | After |
|---|---|---|
| `LDA 99` | `cell 99 = 1000` | `A = 1000`, `cell 99 = 1000` |
| `LDA 1 90` | `X = 5`, `cell 95 = 7` | `A = 7` |

#### STA: put A into the memory

**What it does.** *Store A.* `STA 91` puts the number from A into cell 91. A does not change.

**When you need it.** When a result is ready. A is needed for the next calculation, so the result must be put away.

**Example.** Copy a number from cell 90 to cell 91. No command can do it directly, the number goes through A:

```
90 7

100 LDA 90
101 STA 91
```

**Result:** `cell 91 = 7`, `cell 90 = 7`, `A = 7`

**Be careful.** What was in the cell before is lost. If it was a command of your program, the command is lost too.

| Example | Before | After |
|---|---|---|
| `STA 100` | `A = 3000`, `cell 100 = 5` | `cell 100 = 3000`, `A = 3000` |
| `STA 1 90` | `A = 8`, `X = 5` | `cell 95 = 8` |

#### LDX: take a number to X

**What it does.** *Load X.* `LDX 90` takes the number from cell 90 and puts it into register X. A does not change.

**When you need it.** Before commands with mode 1. X says how far from the address in the command the right cell is.

**Example.** Take the number that is 5 cells after cell 120:

```
90 5
125 7

100 LDX 90
101 LDA 1 120
```

X becomes 5. Then `LDA 1 120` goes to cell 120 + 5 = 125.

**Result:** `X = 5`, `A = 7`

**Be careful.** X has only 15 bits. This is enough for any address, 0 to 32767, but not for a big or a negative number.

| Example | Before | After |
|---|---|---|
| `LDX 99` | `cell 99 = 110` | `X = 110` |

#### STX: put X into the memory

**What it does.** *Store X.* `STX 92` puts the number from X into cell 92. X does not change.

**When you need it.** When X must be changed. The ALU does not calculate with X, so the number makes a trip: from X to the
memory, from there to A, and after the calculation the same way back.

**Example.** X = X + 1:

```
90 5
91 1

100 LDX 90
101 STX 92
102 LDA 92
103 ADD 91
104 STA 92
105 LDX 92
```

X was 5. It goes to cell 92 and then to A, there it becomes 6 and returns through cell 92.

**Result:** `X = 6`, `cell 92 = 6`

**Be careful.** On this trip the number that was in A is lost. If you need it, save it with `STA` first.

| Example | Before | After |
|---|---|---|
| `STX 99` | `X = 110` | `cell 99 = 110` |

### 2.5 Calculate

All these commands take the first number from A and leave the result in A. The old number in A is lost. They also change the flags
S, C, Z and O, which say what the result is like.

#### ADD: add a number to A

**What it does.** `ADD 99` takes the number from cell 99 and adds it to the number in A. Cell 99 does not change.

**When you need it.** For every sum. The CPU can add only to A, so first take one of the numbers there with `LDA`.

**Example.** 2000 + 1000:

```
98 2000
99 1000

101 LDA 98
102 ADD 99
```

A is 2000 after the first command and 3000 after the second.

**Result:** `A = 3000`, `cell 99 = 1000`

**Be careful.** `ADD 5` does not add 5. It adds the number *from cell 5*. To add 5, put 5 into a cell and write the address of this
cell.

| Example | Before | After |
|---|---|---|
| `ADD 99` | `A = 2000`, `cell 99 = 1000` | `A = 3000`, `Z = 0`, `S = 0` |
| `ADD 99` | `A = 5`, `cell 99 = -5` | `A = 0`, `Z = 1`, `S = 0` |

#### SUB: subtract a number from A

**What it does.** *Subtract.* `SUB 91` takes the number from cell 91 and subtracts it from the number in A. Cell 91 does not change.

**When you need it.** To find a difference, or to count down: 5, 4, 3 and so on.

**Example.** 50 - 20:

```
90 50
91 20

100 LDA 90
101 SUB 91
```

**Result:** `A = 30`

**Be careful.** The order is important. It is always *A minus the cell*. If you take 20 to A first and then subtract 50, you get
-30.

| Example | Before | After |
|---|---|---|
| `SUB 99` | `A = 300`, `cell 99 = 200` | `A = 100`, `S = 0` |
| `SUB 99` | `A = 200`, `cell 99 = 300` | `A = -100`, `S = 1` |

#### SHL: multiply A by 2

**What it does.** *Shift Left.* All the bits of A move one place to the left, and a 0 comes in on the right. When you write a 0
after a decimal number, it becomes 10 times greater. With bits it becomes 2 times greater.

<img src="../../app/help/pictures/shift.png" width="600" alt="000101, which is 5, becomes 001010, which is 10. The left bit goes to the flag C">

**When you need it.** To multiply by 2, 4, 8 and so on. PEMIC has no command to multiply by any number.

**Example.** To multiply 5 by 4, multiply it by 2 two times, so `SHL` stands here twice:

```
90 5

100 LDA 90
101 SHL
102 SHL
```

A is 5, then 10, then 20.

**Result:** `A = 20`

**Be careful.** `SHL` has no parameter: it works only with A. The leftmost bit goes to the flag C, so a very big number becomes wrong.

| Example | Before | After |
|---|---|---|
| `SHL` | `A = 5` | `A = 10` |

#### AND: keep only some bits

**What it does.** `AND 91` looks at A and cell 91 bit by bit. (How bits make a number is in
[1.3](#a-reminder-how-bits-make-a-number).) A bit of the result is 1 only if it is 1 in **both** numbers:

| | Bits | Number |
|---|---|---|
| A | 1100 | 12 |
| cell | 1010 | 10 |
| result | 1000 | 8 |

**When you need it.** To look at one part of a number and remove the rest.

**Example.** Is 13 odd? The last bit of every odd number is 1. The number 1 has only this bit, so `AND` removes all the others:

```
90 13
91 1

100 LDA 90
101 AND 91
```

13 is 1101, and only the last bit is left. The answer is 1: yes, it is odd. For an even number it would be 0.

**Result:** `A = 1`

**Be careful.** Do not confuse `AND` with `ADD`. The names differ by one letter, and the compiler accepts both.

| Example | Before | After |
|---|---|---|
| `AND 99` | `A = 12`, `cell 99 = 10` | `A = 8` |

#### OR: set some bits to 1

**What it does.** `OR 91` also works bit by bit. A bit of the result is 1 if it is 1 in **at least one** of the numbers:

| | Bits | Number |
|---|---|---|
| A | 1100 | 12 |
| cell | 1010 | 10 |
| result | 1110 | 14 |

**When you need it.** To set some bits to 1 and leave the others alone.

**Example.** Imagine four lamps, a bit for each. 1000 means that only the left one is on. Turn on the right one too:

```
90 8
91 1

100 LDA 90
101 OR 91
```

1000 becomes 1001: both are on.

**Result:** `A = 9`

**Be careful.** This is not a sum. If the right lamp is already on, `OR` changes nothing: 9 stays 9, and `ADD` would make 10.

| Example | Before | After |
|---|---|---|
| `OR 99` | `A = 12`, `cell 99 = 10` | `A = 14` |
| `OR 99` | `A = 9`, `cell 99 = 1` | `A = 9` |

### 2.6 Compare and jump

Usually the commands are performed one after another. A **jump** writes another address to PC, and the program goes on from there.
So a program can skip some commands or repeat them.

A decision takes two commands. `CMP` compares and leaves the answer in the flags. The jump after it looks at the flags and jumps
or does not jump.

In the tables of the jumps the command stands in cell 120, so without a jump the next one is in cell 121.

#### CMP: compare A with a number

**What it does.** *Compare.* `CMP 91` subtracts the number in cell 91 from A, but the result stays in the ALU. **A does not change.**
Only the flags do:

| A is | Z | S |
|---|---|---|
| equal to the number | 1 | 0 |
| less | 0 | 1 |
| greater | 0 | 0 |

**When you need it.** Before `JE`, `JG` or `JL`.

**Example.** Compare 25 with 40:

```
90 25
91 40

100 LDA 90
101 CMP 91
```

25 - 40 is negative, so S is 1: A is less. A is still 25.

**Result:** `A = 25`, `Z = 0`, `S = 1`

**Be careful.** `CMP` only compares. If there is no jump after it, nothing happens.

| Example | Before | After |
|---|---|---|
| `CMP 99` | `A = 40`, `cell 99 = 40` | `A = 40`, `Z = 1`: they are equal |
| `CMP 99` | `A = 25`, `cell 99 = 40` | `A = 25`, `Z = 0`, `S = 1`: A is less |
| `CMP 99` | `A = 70`, `cell 99 = 40` | `A = 70`, `Z = 0`, `S = 0`: A is greater |

#### JMP: jump always

**What it does.** *Jump.* `JMP 102` writes 102 to PC. The next command is the one in cell 102. It does not look at the flags.

**When you need it.** To skip some commands, or to go back and repeat them.

**Example.** The command in cell 101 is skipped:

```
90 1
91 2

100 JMP 102
101 LDA 90
102 ADD 91
```

A was 0 when the program began, and `LDA 90` was not performed.

**Result:** `A = 2`

**Be careful.** A jump back without any condition never ends. `100 JMP 100` jumps to itself for ever, until you press **Pause**.

| Example | Before | After |
|---|---|---|
| `JMP 200` | | `PC = 200` |

#### JE: jump if equal

**What it does.** *Jump if Equal.* It jumps if the last comparison said "equal", Z = 1. If not, the next command is performed as
usual.

**When you need it.** To do something only if two numbers are the same.

**Example.** A lock. Cell 90 is the code that somebody has entered, cell 91 is the right one. Cell 93 is the door: 0 is closed, 1 is
open.

```
90 1234
91 1234
92 1
93 0

100 LDA 90
101 CMP 91
102 JE 104
103 HLT
104 LDA 92
105 STA 93
```

The codes are equal, so the program jumps to 104 and opens the door. With a wrong code it would come to `HLT` and stop.

**Result:** `cell 93 = 1`

**Be careful.** Do not calculate between `CMP` and the jump: `ADD` and the others change the flags. `LDA` and `STA` do not.

| Example | Before | After |
|---|---|---|
| `JE 200` | `Z = 1` | `PC = 200` |
| `JE 200` | `Z = 0` | `PC = 121` |

#### JG: jump if greater

**What it does.** *Jump if Greater.* It jumps if A was greater than the number in `CMP`. Otherwise the next command is performed.

**When you need it.** To find the greater number, or not to let a number become too big.

**Example.** The number must not be greater than 100. If it is, take 100 instead:

```
90 130
91 100

100 LDA 90
101 CMP 91
102 JG 104
103 HLT
104 LDA 91
```

130 is greater than 100, so the program jumps to 104, and A becomes 100. With 70 it would stop at `HLT`, and A would stay 70.

**Result:** `A = 100`

**Be careful.** Equal is not greater: if both numbers are 100, there is no jump.

| Example | Before | After |
|---|---|---|
| `JG 200` | `Z = 0`, `S = 0`, `O = 0` | `PC = 200` |
| `JG 200` | `Z = 0`, `S = 1`, `O = 0` | `PC = 121` |
| `JG 200` | `Z = 1`, `S = 0`, `O = 0` | `PC = 121` |

#### JL: jump if less

**What it does.** *Jump if Less.* It jumps if A was less than the number in `CMP`. Otherwise the next command is performed.

**When you need it.** To find the smaller number, or to repeat something while a counter is less than the last number.

**Example.** Remove the minus. If the number is less than 0, calculate 0 - number:

```
90 -7
91 0

100 LDA 90
101 CMP 91
102 JL 104
103 HLT
104 LDA 91
105 SUB 90
```

-7 is less than 0, so the program jumps to 104 and calculates 0 - (-7).

**Result:** `A = 7`

**Be careful.** There is no command "jump if less or equal". Write two jumps one after another: `JL`, then `JE` to the same address.

| Example | Before | After |
|---|---|---|
| `JL 200` | `Z = 0`, `S = 1`, `O = 0` | `PC = 200` |
| `JL 200` | `Z = 0`, `S = 0`, `O = 0` | `PC = 121` |
| `JL 200` | `Z = 1`, `S = 0`, `O = 0` | `PC = 121` |

<details>
<summary>Why is the flag O in these tables?</summary>

It is 0 almost always. It becomes 1 only if the result is too big for 24 bits, and then the sign S is wrong. The jumps take this
into account: `JG` jumps if Z = 0 and S is equal to O, `JL` jumps if S is not equal to O.
</details>

### 2.7 Work with ports

A port is a door to the outside world. A keyboard or a lamp would be connected to it. There are four, 0 to 3, and each holds a
number from 0 to 255.

#### IN: take a number from a port

**What it does.** *Input.* `IN 0` takes the number from port 0 and puts it into A. The port does not change.

**When you need it.** To get a number from outside: from a person or from a device.

**Example.** Take the number from port 0 and remember it in cell 90. In the port is 65: `port 0 = 65`

```
100 IN 0
101 STA 90
```

**Result:** `A = 65`, `cell 90 = 65`

**Be careful.** The 0 here is the number of a port, not the address of a cell. And `IN` does not wait for a new number, it takes what
is in the port now.

| Example | Before | After |
|---|---|---|
| `IN 2` | `port 2 = 65` | `A = 65` |

#### OUT: put A into a port

**What it does.** *Output.* `OUT 3` puts the number from A into port 3. A does not change.

**When you need it.** To show a result outside or to send it to a device.

**Example.** Show the number from cell 90 in port 3:

```
90 65

100 LDA 90
101 OUT 3
```

**Result:** `port 3 = 65`, `A = 65`

**Be careful.** A port has only 8 bits, so it gets only the lowest 8 bits of A. The greatest number is 255. 300 does not fit, and the
port shows 300 - 256 = 44.

| Example | Before | After |
|---|---|---|
| `OUT 3` | `A = 65` | `port 3 = 65` |
| `OUT 3` | `A = 300` | `port 3 = 44` |

### 2.8 Stop

#### HLT: stop the computer

**What it does.** *Halt.* The computer stops. The commands after it are not performed.

**When you need it.** At the end of a program, and wherever the program must not go further, as in the example of
[`JE`](#je-jump-if-equal).

**Example.** The command in cell 102 is never performed:

```
90 5
91 8

100 LDA 90
101 HLT
102 LDA 91
```

**Result:** `A = 5`

**Be careful.** The simulator also stops when the next cell is empty or holds a number, so many small programs here have no `HLT`.
But with it everybody sees where the end is.

| Example | Before | After |
|---|---|---|
| `HLT` | | the program has ended |

### 2.9 Serve an interrupt

An interrupt is an urgent signal. The CPU leaves the program, performs other commands, the **procedure** of the interrupt, and
returns. The three commands of this group are needed only there. **You can skip them now** and come back when you read
[5.7](#57-something-urgent-interrupts).

#### IRET: return from an interrupt

**What it does.** *Interrupt Return.* When an interrupt begins, the CPU saves the address of the next command in cell 256 and sets
M to 1. `IRET` takes the address back to PC and sets M to 0. The program goes on from where it stopped.

**When you need it.** It is the last command of every procedure.

**Example.** The program in cell 100 only waits. The procedure for interrupt 1 begins in cell 200, and this address is in cell 1:

```
1 200
90 7

100 JMP 100

200 LDA 90
201 IRET
```

When interrupt 1 comes, the procedure takes 7 to A and returns to cell 100.

**Result:** `A = 7`, `M = 0`, `PC = 100`

**Be careful.** Do not keep your own numbers in cell 256. If the address there is lost, the program cannot return.

| Example | Before | After |
|---|---|---|
| `IRET` | `cell 256 = 103`, `M = 1` | `PC = 103`, `M = 0` |

#### STSW: save the flags

**What it does.** *Store the Status Word.* The five flags together make one number, the status word. `STSW 91` puts it into cell 91.
The flags do not change. Every flag that is 1 adds its own number:

| Flag | M | Z | O | C | S |
|---|---|---|---|---|---|
| adds | 16 | 8 | 4 | 2 | 1 |

**When you need it.** At the beginning of a procedure, if it calculates something. Its calculations change the flags, and the program
may still need the old ones.

**Example.** 40 is equal to 40, so Z is 1. Save the flags:

```
90 40

100 LDA 90
101 CMP 90
102 STSW 91
```

Only Z is 1, and it counts as 8.

**Result:** `cell 91 = 8`, `Z = 1`

**Be careful.** `STSW` does not save A. For this you need `STA`.

| Example | Before | After |
|---|---|---|
| `STSW 99` | `Z = 1`, `S = 0` | `cell 99 = 8` |

#### LDSW: return the flags

**What it does.** *Load the Status Word.* `LDSW 92` takes the number from cell 92 and sets all five flags as they are written in it.

**When you need it.** At the end of a procedure, to return the flags that `STSW` has saved.

**Example.** Save the flags, spoil them with a calculation and return them:

```
90 40
91 1

100 LDA 90
101 CMP 90
102 STSW 92
103 ADD 91
104 LDSW 92
```

After `CMP` Z is 1. `ADD` makes 41, and Z becomes 0. `LDSW` makes it 1 again.

**Result:** `Z = 1`, `A = 41`

**Be careful.** M is changed too. Load only what `STSW` has saved: with a wrong number M can become 1, and then all interrupts wait.

| Example | Before | After |
|---|---|---|
| `LDSW 99` | `cell 99 = 3` | `Z = 0`, `C = 1`, `S = 1` |

---

## Part 3. The simulator

### 3.1 Install it

1. Open the [latest release](https://github.com/IliaRakhlevski/PEMIC-Simulator-CPP/releases/latest) and download the zip
   whose name begins with `PEMIC-Interactive`.
2. Unzip it and start `PEMIC Interactive Computer Simulator.exe`. Nothing else has to be installed.

You need 64-bit Windows 10 or 11. The program has no digital signature, so Windows may show "Windows protected your PC".
Press **More info**, then **Run anyway**.

### 3.2 The window

![The window with six numbered areas](../images/guide/window.png)

| | | |
|---|---|---|
| **1** | Menu | **New Run** loads the same program again, **Save Report** saves the log to a file, **Help** explains every part of the computer |
| **2** | Editor | here you write a program |
| **3** | Buttons | here you run it: fast, slowly, step by step, or back |
| **4** | The computer | here you see what happens |
| **5** | The current movement | what is happening now, in words |
| **6** | Log | everything that has happened since the start |

A small program is already loaded, so you can press **Run** at once and just watch. Press **Pause** when you have seen
enough.

In the middle is the computer from Part 1:

![The computer with five numbered parts](../images/guide/computer.png)

| | |
|---|---|
| **1** | Memory: on the left the address, on the right what the cell holds |
| **2** | CPU: its registers and flags |
| **3** | ALU |
| **4** | Buses, on the right to the memory, on the left to the ports |
| **5** | Ports |

If you forget what something is, **right-click it**, and the program will tell you.

### 3.3 The buttons

<img src="../images/guide/controls.png" width="620" alt="The buttons, each with an explanation">

**Command, Tick, Movement** are steps of three sizes. The right arrow goes forward, the left arrow goes back.

- **Command** performs a whole command.
- **Tick** is one tick of the clock. There are 8 of them in a command: 4 to fetch it, 4 to execute it, see
  [1.8](#18-how-a-command-is-performed).
- **Movement** is the smallest step: *one* register, flag, bus, port or cell gets a new value. The value can come from another
  place, for example from a cell to the data bus. Or it can be made on the spot: PC grows by 1, a flag becomes 1, the ALU
  puts its result into Result.

**Clear Memory** erases all the cells from the address in **From** to the address in **To**, these two included. With 100 and
200 it erases cells 100, 101, 102 and so on to 200.

A button is grey when it makes no sense at the moment. For example, there is nothing to go back to before the program has
started.

---

## Part 4. Run a program

### 4.1 Your first program

It is the program from [2.1](#21-what-a-program-looks-like). It adds two numbers: 2000 + 1000.

#### Open it

1. Press **F1**, or **Help** in the menu.
2. Go down to **Examples**, the end of the page, and choose **Add two numbers**.
3. Press **Open in the editor**.

<img src="../images/guide/open-example.png" width="570" alt="The page of the example, the link &quot;Open in the editor&quot; is marked">

#### Read it

<img src="../images/guide/editor.png" width="580" alt="The editor with the program, its parts are explained">

| Line | What it means |
|---|---|
| `101` | start with the command in cell 101 |
| `5` | five lines follow |
| `98  2000` | put the number 2000 into cell 98 |
| `99  1000` | put the number 1000 into cell 99 |
| `101 LDA 98` | take the number from cell 98 to A |
| `102 ADD 99` | add the number from cell 99 to A |
| `103 STA 100` | put A into cell 100 |

#### Run it

Press **Run**. The program goes slowly, one movement in a second, so that you can follow it. If you do not want to wait, turn on
**Fast Run**.

When the program ends, look at the memory:

<img src="../images/guide/result.png" width="430" alt="The memory after the run, cell 100 holds 3000">

Cell 100 was empty, and now it holds the result, **3000**. The orange row is the next command. Cell 104 is empty, there is
nothing more to do, and so the program has stopped.

#### Now you

1. In the editor, write `7` instead of `2000`.
2. Press **Compile**. The new program goes to the memory.
3. Press **Run**. What is in cell 100 now?

<details>
<summary>Answer</summary>

1007, because 7 + 1000 = 1007.

If you see 3000 again, you have forgotten to press **Compile**: the editor holds only the text, and the computer
performs what is in the memory.
</details>

### 4.2 Look inside

You know what the program does. Now you will see how.

#### Go tick by tick

Open the example again, or press **New Run** in the menu if you have not changed it. Then press the right arrow next to **Tick**
again and again, without hurry, and watch the computer.

![The number 1000 goes from cell 99, which is blue, to the data bus, which is red](../images/guide/movement.png)

`ADD 99` is being performed here, and the number 1000 has just left cell 99. It is on the data bus, on its way to the CPU. The
orange row in the memory is the command itself.

#### What the colours mean

**Red is what is changing now.** Only one place is red at a time. **Blue shows where the new value comes from.** There are three
cases:

| What happens | Blue | Red |
|---|---|---|
| **A value is copied** from one place to another | the place it comes from | the place it comes to |
| **A new value is calculated** | everything it is calculated from | the place of the result |
| **A value is simply set**, for example E = 1 or PC + 1 | nothing | the place that changes |

The picture above is the first case. A moment later comes the second: the ALU adds, **Result** becomes red, and two places are blue, A and
MBR. The number 3000 has not come from anywhere, it has just been made of these two.

<img src="../images/guide/calculate.png" width="460" alt="The ALU adds: A and MBR are blue, Result is red">

After that the flags S, C, Z and O change one by one. **Result** is blue all this time, because the flags describe it.

The line at the bottom always says the same in words.

#### Follow the cycles

The name of the current cycle is written above the boxes **t0 – t3**: first FETCH, then EXECUTE. Compare what you see with the
table in [1.8](#18-how-a-command-is-performed).

Three commands take 3 * 8 = 24 ticks. At the end you see **Ticks: 25**: in one more tick the computer finds that cell 104 is empty,
and stops.

One tick can contain several movements. To see them one by one, use the arrows next to **Movement**. To pass a whole
command, use **Command**.

#### Too fast? Go back

The left arrows undo what the right arrows did. The whole computer goes back: the registers, the buses and the memory. So
you can look at the same moment as many times as you like.

#### Ask why

Go forward until register A holds 3000. This is tick 15. Now right-click A and choose **What is A?**

<img src="../images/guide/right-click.png" width="520" alt="Register A holds 3000, and the menu over it offers What is A?">

Help opens and answers two questions: what the register is, and why it holds this number now.

<img src="../images/guide/why.png" width="400" alt="Register A now: 3000. It came from Result in the ALU, when ADD 0 99 from cell 102 was performed, tick 15">

This works with every register, bus, port and cell of the memory.

#### Now you

1. Go back until A holds 2000. Which command has put it there? Ask A.
2. Turn the switch from **Text** to **Bits**. What does the command in cell 101 look like now?

<details>
<summary>Answer</summary>

1. `LDA 98` has put 2000 into A.
2. Like a number: only 0s and 1s. In the memory there is no difference between a command and a number. It becomes a command
   only when the CPU fetches it to perform it.
</details>

---

## Part 5. Write your own programs

In all these programs the same thing is done: write the program into the editor instead of the old one, press **Compile**, then
**Run**.

### 5.1 A calculation

Let us calculate 50 + 30 - 20. Three numbers need three cells, the commands need four, and one more cell is for the result.
Here the numbers begin at 90 and the commands at 100:

```
; 50 + 30 - 20
; the first command
100
; number of lines
7

90 50
91 30
92 20

100 LDA 90
101 ADD 91
102 SUB 92
103 STA 93
```

Cell 93 holds **60**.

**Save** writes the program to a file, and **Open** brings it back.

#### Now you

Write a program that calculates 100 - 30 - 30 and puts the result into cell 95.

<details>
<summary>Answer</summary>

One of many ways. The number 30 is used twice, but one cell is enough for it:

```
; 100 - 30 - 30
100
6

90 100
91 30

100 LDA 90
101 SUB 91
102 SUB 91
103 STA 95
```

Cell 95 holds 40.
</details>

---

### 5.2 When something is wrong

Everybody makes mistakes. Here are two at once:

<img src="../images/guide/mistake.png" width="620" alt="The editor with two red lines, and the messages of the compiler under the program">

The compiler marks the lines and says what is wrong with each. The program is not loaded until everything is correct.
These are the most common messages:

| The line | The message | What to do |
|---|---|---|
| `101 AD 91` | First operand must be command | there is no command `AD`: correct the name |
| `100 LDA` | Command has parameters | `LDA` needs a parameter, the address of a cell |
| `LDA 90` | Command location error | the line must begin with its own address |
| `100 LDA 90 ; first` | Wrong number of operands | a comment needs a line of its own |
| | Number of lines doesn't match the second line parameter | count the lines again, without comments and empty lines |

The compiler checks how the program is written, not what it does. Some mistakes are seen only during the run. For example,
if a command takes a number from an empty cell, the program stops and says `ERROR: Empty assembly line`. Then look at the
command with the orange row: is its address right?

---

### 5.3 Make a decision

In 5.1 the commands were performed one after another. A real program must choose: do this or that. Let us find the
greater of two numbers.

<img src="../images/guide/condition.svg" width="560" alt="A = the first number. Is A greater than the second? If yes, put A into cell 92. If no, first A = the second number">

```
; The greater of two numbers
100
7

90 25
91 40

100 LDA 90
101 CMP 91
102 JG 104
103 LDA 91
104 STA 92
```

Two commands work together here:

- `CMP 91` **compares** A with the number in cell 91. It changes neither of them, it only remembers how they differ.
- `JG 104` means *jump if greater*: if A was greater, go to cell 104. If not, go on to the next command as usual.

Here A is 25, and it is not greater than 40. There is no jump, `LDA 91` takes 40 to A, and **40** goes to cell 92.

#### How does it remember?

Load the program and press the right arrow next to **Command** twice, for `LDA` and `CMP`:

<img src="../images/guide/compare.png" width="430" alt="The computer after CMP: the flags show S = 1, A is still 25">

| | |
|---|---|
| **1** | The five small boxes are **flags**. Each says only yes (1) or no (0). **S** is 1: the result is negative. **Z** is 0: the result is not zero. The others are not needed now |
| **2** | A is still 25 |
| **3** | `CMP` is really a subtraction: the ALU has calculated 25 - 40, and this row of ones is -15. But the result stays here |

A negative result means that A was less. If the result is zero, the numbers are equal. The jumps look at the flags:

| Command | Jumps if |
|---|---|
| `JG` | A was greater |
| `JL` | A was less |
| `JE` | they were equal |
| `JMP` | always, without looking |

Press the arrow once more. **PC**, the register with the address of the next command, becomes 103: no jump.

#### Now you

1. Change cell 90 to 70 and run the program again, command by command. Where does `JG` go now?
2. Change one command so that the program finds the *smaller* number.

<details>
<summary>Answer</summary>

1. To cell 104. `LDA 91` is skipped, A stays 70, and 70 goes to cell 92.
2. `102 JL 104` instead of `102 JG 104`.
</details>

---

### 5.4 Repeat: a loop

A jump can also go **back**. Then the same commands are performed again, and a short program can do a lot of work. In a recipe
this is "add a spoon of flour and stir, 5 times". This program calculates 1 + 2 + 3 + 4 + 5:

<img src="../images/guide/loop.svg" width="560" alt="sum = sum + number, number = number + 1. Is the number not greater than 5? If yes, go back to the beginning. If no, the end">

```
; 1 + 2 + 3 + 4 + 5
100
13

; sum, number, step, last number
90 0
91 1
92 1
93 5

; sum = sum + number
100 LDA 90
101 ADD 91
102 STA 90

; number = number + 1
103 LDA 91
104 ADD 92
105 STA 91

; not greater than 5: once more
106 CMP 93
107 JL 100
108 JE 100
```

There is no jump "less or equal", so there are two: `JL` and, if it has not jumped, `JE`.

This is what the two cells hold after every round:

| Round | Cell 90, the sum | Cell 91, the number |
|---|---|---|
| before the start | 0 | 1 |
| 1 | 1 | 2 |
| 2 | 3 | 3 |
| 3 | 6 | 4 |
| 4 | 10 | 5 |
| 5 | 15 | 6 |

After round 5 the number is 6. It is neither less than 5 nor equal to it, so there is no jump, and the program ends. The
answer is **15**.

<img src="../images/guide/sum.png" width="460" alt="The memory after the run: cell 90 holds 15, cell 91 holds 6">

Turn on **Fast Run** if you want only the answer. To see one round, go step by step with **Command**.

#### If it never ends

A mistake in a loop can make it endless: the condition is always true, and the program goes round and round. Nothing bad
happens. Press **Pause**, correct the program and press **Compile**.

#### Change a number without the editor

You do not need to change the text to try another number. Press **New Run**, **double-click** cell 93 in the memory, write
100 and press Enter:

<img src="../images/guide/edit-cell.png" width="460" alt="Cell 93 in the memory is being edited">

Turn on **Fast Run** and press **Run**. The same 9 commands add the numbers from 1 to 100, and cell 90 holds **5050**.

#### Now you

Write a program that calculates 7 * 6. PEMIC has no command to multiply, but you can add 7 six times.

<details>
<summary>Answer</summary>

Cell 93 counts the rounds from 6 down to 0:

```
; 7 * 6
100
13

; result, number, 1, rounds, 0
90 0
91 7
92 1
93 6
94 0

; result = result + 7
100 LDA 90
101 ADD 91
102 STA 90

; one time less
103 LDA 93
104 SUB 92
105 STA 93

; still greater than 0: once more
106 CMP 94
107 JG 100
```

Cell 90 holds 42.
</details>

#### Try more

Ready programs from Help. Open them as in [4.1](#41-your-first-program): **F1**, **Examples**, **Open in the editor**.

| Example in Help | What it does | What to look at |
|---|---|---|
| **Double a number in a loop** | doubles 10 while it is less than 60 | turn the switch to **Bits**: the same bits of A move to the left |
| **Count to 20** | adds 1 until the number is 20 | the flag Z: it becomes 1 only at the end, and `JE` leaves the loop |

---

### 5.5 Many numbers: an array

Numbers that stand in neighbouring cells are called an **array**. To add five numbers you could write five commands `ADD`. But
for a thousand numbers? One command is enough if its address changes every time, and this is the job of **X**.

<img src="../images/guide/array.svg" width="560" alt="X points to the cells 120, 121, 122, 123, 124 one after another. ADD 1 0 takes the number from cell 0 + X">

```
; The sum of an array
100
20

; sum, step, address of the number, last address
90 0
91 1
92 120
93 124

; X = the address, sum = sum + number
100 LDX 92
101 LDA 90
102 ADD 1 0
103 STA 90

; the address of the next number
104 LDA 92
105 ADD 91
106 STA 92

; not after the last one: once more
107 CMP 93
108 JL 100
109 JE 100
110 HLT

; the array
120 5
121 8
122 2
123 10
124 7
```

It is the loop from [5.4](#54-repeat-a-loop), but now it counts **addresses**: 120, 121, 122, 123, 124. The most important line is
`ADD 1 0`. Its mode is 1, so the address is 0 + X. In the first round it takes cell 120, in the second cell 121, though the
command is always the same.

Cell 90 holds **32**.

Go to `ADD 1 0` tick by tick. When MAR becomes red, **two** places are blue: IR and X. The address has just been calculated
from both.

#### Now you

Find the **greatest** number of the array. You need a loop like this one and a decision from [5.3](#53-make-a-decision).

<details>
<summary>Answer</summary>

Cell 90 holds the greatest number that was seen so far. It begins with 0, because all the numbers here are greater than 0.

```
; The greatest number of an array
100
22

; greatest, step, address of the number, last address
90 0
91 1
92 120
93 124

; take the next number, compare it with the greatest
100 LDX 92
101 LDA 1 0
102 CMP 90
103 JG 105
104 JMP 106
; it is greater: remember it
105 STA 90

; the address of the next number
106 LDA 92
107 ADD 91
108 STA 92

; not after the last one: once more
109 CMP 93
110 JL 100
111 JE 100
112 HLT

; the array
120 5
121 8
122 2
123 10
124 7
```

Cell 90 holds 10.
</details>

#### Try more

Two more programs with X from **Examples** in Help:

| Example in Help | What it does | What to look at |
|---|---|---|
| **Subtract with register X** | calculates 300 - 200, the address of the numbers is in X | MAR: in the commands are 0, 1 and 2, but MAR gets 110, 111 and 112 |
| **Fill an array** | writes the numbers from 1 to 10 into an array | run it with **Fast Run**, then go back command by command: the cells become empty again |

---

### 5.6 Talk to the outside world: ports

Until now all the numbers were in the program. A real computer gets them from outside and shows its answers outside. This
program takes a number from port 0, multiplies it by 2 and shows the result in port 1:

```
; Port 1 = port 0 * 2
100
4

100 IN 0
101 SHL
102 OUT 1
103 JMP 100
```

It never ends, and this is right: a device works as long as it is switched on.

1. Press **Compile**, turn on **Fast Run** and press **Run**.
2. **Double-click port 0**, write 21 and press Enter.

<img src="../images/guide/ports.png" width="340" alt="Port 0 holds 21, port 1 shows 42">

Port 1 shows **42** at once. Write another number into port 0: the program goes on running, and the answer changes. Press
**Pause** when you have seen enough.

Now write 200. Port 1 shows 144, not 400: a port holds only 8 bits, the greatest number is 255, and 400 - 256 = 144.

#### Now you

Write a program that shows in port 2 the sum of ports 0 and 1.

<details>
<summary>Answer</summary>

There is no command that adds a port, so the first number waits in the memory:

```
; Port 2 = port 0 + port 1
100
6

100 IN 0
101 STA 90
102 IN 1
103 ADD 90
104 OUT 2
105 JMP 100
```

With 30 in port 0 and 12 in port 1, port 2 shows 42.
</details>

---

### 5.7 Something urgent: interrupts

The program in 5.6 asks port 0 again and again, even if nothing has changed. This is like going to the door every minute to
see if a guest has come. It is better to have a doorbell. In a computer the doorbell is an **interrupt**.

When an interrupt comes, the CPU leaves the program, does the urgent work and returns. The urgent work is written in a
**procedure**: commands that end with `IRET`.

Our cook does the same. The bell rings, the cook puts a bookmark into the recipe, opens the door and then goes on from the same
line. The bookmark of the CPU is cell 256: the address of the next command is saved there.

<img src="../../app/help/pictures/interrupt.png" width="600" alt="After a command of the program an interrupt leads to the procedure, and IRET returns to the next command of the program">

There are 256 interrupts, 0 to 255. How does the CPU know where the procedure is? **The cell with the number of the interrupt
holds the address of its procedure.** For interrupt 1 it is cell 1.

This program counts how many times interrupt 1 has come:

```
; Interrupt 1 counts in port 3
100
13

; the procedure for interrupt 1 is in cell 200
1 200

; the count, how much to add
90 0
91 1

; the program does nothing, it only waits
100 JMP 100

; save A and the flags
200 STA 92
201 STSW 93
; count = count + 1, show it
202 LDA 90
203 ADD 91
204 STA 90
205 OUT 3
; return the flags and A, go back
206 LDSW 93
207 LDA 92
208 IRET
```

1. Press **Compile**, turn on **Fast Run** and press **Run**.
2. **Click row 1** in the table **INT**. Click it a few times more.

![Row 1 of the table INT is marked, port 3 shows 3](../images/guide/interrupt.png)

Every click adds 1 to port 3.

#### What the CPU does

1. It finishes the current command. An interrupt never comes in the middle of it.
2. The lowest number that waits goes to **ICODE**, here 1.
3. PC, the address of the next command, is saved in cell 256. M becomes 1: other interrupts must wait.
4. The address of the procedure, 200, goes from cell 1 to PC.
5. The procedure works. `IRET` takes the saved address back to PC, and M becomes 0.

To see it, turn off **Fast Run**, press **Pause**, click row 1 and go on tick by tick. Between EXECUTE and FETCH there is a new
cycle, **INTERRUPT**.

#### Why save A and the flags?

The program does not know that it was interrupted. Imagine that the interrupt comes between `CMP` and `JG`. If the procedure
changes the flags, the program jumps to the wrong place, and nobody understands why. So a procedure leaves everything as it
found it. Our program only waits, and here it would work without saving too. But it is a good habit.

#### Now you

Add interrupt 2: it makes the count 0 again.

<details>
<summary>Answer</summary>

`LDA` does not change the flags, so this procedure has to save only A:

```
; Interrupt 1 counts, interrupt 2 begins again
100
21

1 200
2 210

; the count, how much to add, zero
90 0
91 1
94 0

100 JMP 100

; interrupt 1
200 STA 92
201 STSW 93
202 LDA 90
203 ADD 91
204 STA 90
205 OUT 3
206 LDSW 93
207 LDA 92
208 IRET

; interrupt 2
210 STA 92
211 LDA 94
212 STA 90
213 OUT 3
214 LDA 92
215 IRET
```

Both procedures can use cell 92: while one of them works, the other must wait.
</details>

#### Try more

The last two programs from **Examples** in Help. Each page says what to click:

| Example in Help | What it does | What to look at |
|---|---|---|
| **An interrupt ends a loop** | repeats the same thing until interrupt 1 comes | cell 256: the address of the next command is saved there |
| **Ports and interrupts** | two interrupts read two ports and add the numbers | port 3: 100 + 200 is 44 there, because a port has only 8 bits |

---

Now you know the whole computer: every part, every command and how they work together. If you forget something, press **F1**: in
**Help** there is a page about every command and every part.
