# Assembler - Course 20465

A two-pass assembler written in C for a custom assembly language, as required by the Open University course 20465.

## Features

- Two-pass assembly algorithm
- Symbol table with support for labels, entries, and externals
- 16 machine instructions with all 4 addressing modes
- Generates `.ob`, `.ent`, and `.ext` output files
- Full error detection and reporting

## Build

```bash
make
```

Requires `gcc` with `-Wall -ansi -pedantic` compliance.

## Usage

```bash
./assembler file1 [file2 ...]
```

File names are provided **without** the `.as` extension. For example:

```bash
./assembler examples/valid_input
```

This produces `valid_input.ob`, and optionally `valid_input.ent` / `valid_input.ext`.

## Addressing Modes

| Mode | Syntax | Description |
|------|--------|-------------|
| 0 - Immediate | `#n` | Literal integer value |
| 1 - Direct | `LABEL` | Memory address of label |
| 2 - Relative | `&LABEL` | Distance from current instruction to label |
| 3 - Register | `r0`–`r7` | Register operand |

## Instructions

| Instruction | Operands | Description |
|-------------|----------|-------------|
| `mov src, dst` | 2 | Copy src to dst |
| `cmp src, dst` | 2 | Compare (set Z flag) |
| `add src, dst` | 2 | dst = dst + src |
| `sub src, dst` | 2 | dst = dst - src |
| `lea src, dst` | 2 | Load effective address |
| `clr dst` | 1 | Clear (set to 0) |
| `not dst` | 1 | Bitwise NOT |
| `inc dst` | 1 | Increment by 1 |
| `dec dst` | 1 | Decrement by 1 |
| `jmp dst` | 1 | Unconditional jump |
| `bne dst` | 1 | Branch if not equal (Z=0) |
| `jsr dst` | 1 | Jump to subroutine |
| `red dst` | 1 | Read character from stdin |
| `prn dst` | 1 | Print character to stdout |
| `rts` | 0 | Return from subroutine |
| `stop` | 0 | Halt execution |

## Output Files

- **`.ob`** — Object file with machine code in hexadecimal
- **`.ent`** — Entry points (symbols declared with `.entry`)
- **`.ext`** — External symbol references (symbols declared with `.extern`)

## Project Structure

```
assembler/
├── main.c           - Entry point, processes command-line arguments
├── first_pass.c/h   - First pass: builds symbol table and partial code image
├── second_pass.c/h  - Second pass: completes encoding and collects extern refs
├── parser.c/h       - Source line parser
├── symbol_table.c/h - Symbol table management
├── code.c/h         - Machine word encoding and instruction table
├── output.c/h       - Output file generation
├── utils.c/h        - Utility functions and error reporting
├── globals.h        - Global constants and types
├── Makefile         - Build system
└── examples/        - Sample input files
```
