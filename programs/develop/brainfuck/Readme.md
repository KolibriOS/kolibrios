# KolibriOS Brainfuck Interpreter

A port of my Linux Brainfuck Interpreter (`bf-x86asm-compiler`) to KolibriOS.

## Usage
The interpreter uses the `console.obj` library for its window:
1. **brainfuck**: starts the REPL, where a line is either a command or Brainfuck code
2. **brainfuck file**: runs the program of the file, then starts the REPL

In the ISO it is in `/kolibrios/develop/brainfuck/`, together with the `examples`.

## REPL Commands
- `help`: show the commands and the Brainfuck instructions
- `run <file>`: run the program of the file on a clean tape
- `reset`: clear the tape
- `clear`: clear the screen
- `exit`: quit

The tape is kept between REPL lines until `reset` or `run`.

## Technical Details
The program is compiled into a list of instructions, each holding the address of the code that runs it and its operand, and runs by jumping from one instruction to the next (direct threaded dispatch). Runs of `+` and `-` and runs of `>` and `<` become one instruction with their sum, runs of `.` and `,` one instruction with their count. Each bracket holds the address of the instruction after its pair. Output is line buffered, to minimize redraws of the console.

## Limitations
- The tape has 30000 cells of 8 bits, and it wraps around at both ends
- A program file must be at most 64 KB
- The elf-compiler of the original project was not ported

## Examples
- `helloworld.bf`: Hello World!
- `factor.bf`: factors an integer, by Brian Raiter, GNU GPL
- `dbf2c.bf`, `dquine.bf`, `square.bf`: a Brainfuck to C translator, a
  quine and square numbers, by Daniel B. Cristofani, CC BY-SA 4.0
  (https://brainfuck.org/)

Original interpreter repo: [link](https://github.com/danieldamilare/bf-x86asm-compiler/tree/master)
