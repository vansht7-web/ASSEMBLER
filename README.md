# Custom Assembler and CPU Emulator

A powerful, custom two-pass assembler and CPU emulator written in C++. This project is designed to translate custom assembly language instructions into machine code, execute them in an emulated environment, and provide comprehensive debugging capabilities through execution tracing and memory dumping.

## Features

- **Two-Pass Assembler**: Efficiently resolves forward references and translates assembly instructions into machine code.
- **CPU Emulator**: Executes the compiled machine code in a simulated memory environment.
- **Robust Debugging Tools**: 
  - Generates `.lst` (list) files showing the assembly code alongside its compiled machine code.
  - Produces `.log` files containing a detailed execution trace and memory dumps.
- **Error Handling**: Detects and reports various syntax and execution errors (e.g., invalid opcodes, duplicate labels, memory out-of-bounds access).
- **Infinite Loop Protection**: Built-in instruction execution limit that safely terminates execution if a program enters an infinite loop.

## Project Structure

- `assembler1.cpp`: The core implementation of the two-pass assembler. Responsible for parsing the `.asm` file, building the symbol table, and generating the object code (`.o`) and list file (`.lst`).
- `emulator.cpp`: The emulator implementation. Reads the object code, executes the instructions step-by-step, and outputs the execution trace and memory dump to a `.log` file.
- `*.asm`: Sample assembly language files used for testing.

## How to Build

A modern C++ compiler (like GCC or Clang) is required to build this project.

```bash
# Compile the assembler
g++ assembler1.cpp -o asm

# Compile the emulator
g++ emulator.cpp -o emulator
```

## Usage

### 1. Assembling Code
Pass your `.asm` file to the assembler to generate the machine code and list file.

```bash
./asm <filename>.asm
```
*Outputs:*
- `<filename>.o` (Object code/Machine code)
- `<filename>.lst` (List file for debugging)

### 2. Emulating Code
Run the generated object file through the emulator to execute it.

```bash
./emulator <filename>.o
```
*Outputs:*
- `<filename>.log` (Contains the step-by-step execution trace and a post-execution memory dump)

## Example

Given a sample assembly file `bubblesort.asm`:

1. Run the assembler: `.\asm.exe bubblesort.asm`
2. Run the emulator: `.\emulator.exe bubblesort.o`
3. View the trace: Check `bubblesort.log` to view the registers, program counter state, and memory dump.

## Error Handling Scenarios Handled
- **Syntax Errors**: Missing operands, invalid mnemonics.
- **Label Errors**: Duplicate label definitions, branching to undefined labels.
- **Runtime Errors**: Exceeding the maximum instruction execution limit (infinite loops).
