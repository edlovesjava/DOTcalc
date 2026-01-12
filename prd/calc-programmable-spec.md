# DOTcalc Programmable Calculator Specification

## Overview

Extends DOTcalc into a programmable calculator with memory, stack, and program execution capabilities.

## Display Layout

```
Row 0: Register A (accumulator)
Row 1: Register B (input/operand)
Row 2: (reserved)
Row 3: Stack pointer (0-8 LEDs, left to right showing SP position)
Row 4: Memory address (calc mode) / Program counter (run mode)
Row 5: Flags (C Z S O) on right + Operation sprite row 1 on left
Row 6: Operation sprite row 2
Row 7: Operation sprite row 3
```

Row 3 shows stack usage: LEDs lit from left indicate slots used.
Row 4 context-dependent: memory address in calc mode, PC in run mode.

## Modes

### Calculator Mode (Current)
Standard calculator operation with A/B registers.

### Program Mode (Opcode Mode)
Program mode has four sub-modes:

| Sub-Mode | Description |
|----------|-------------|
| Select Instruction | Choose program slot (0-7) to edit, shown on Row 4 |
| Edit Op | Edit selected instruction, opcode shown on Row 0 |
| Operation | Navigate menu to select operation for current slot |
| Run | Execute program with debugging support |

#### Instruction Format (8 bits)

```
[4][3][2][1][0] [2][1][0]
 └─── opcode ───┘ └ operand ┘
   (5 bits)        (3 bits)
```

- **Opcode**: 5 bits (high nibble + bit 4) = 32 possible operations
- **Operand**: 3 bits (low nibble - bit 3) = 0-7 address for jumps/memory

#### Edit Principle

All bit editing happens on Row 1 (B register), then latched to destination:
- In calculator mode: B is operand for operation on A
- In program mode: B is edited, then stored to Row 0 as opcode

Some operations require a full 8-bit operand (e.g., load immediate), entered via Row 1 after opcode.

**Two ways to enter an opcode:**

| Method | Description |
|--------|-------------|
| Binary Entry | Edit bits on Row 1, chord to latch as opcode on Row 0 |
| Menu Select | Chord to enter operation selector, pick from sprites, auto-fills Row 0 |

## New Operations

### Unary Operations (Main Menu)

| Sprite | Name | Description | Formula |
|--------|------|-------------|---------|
| `.**`<br>`.**`<br>`.*.` | INC | Increment A | A = A + 1 |
| `**.`<br>`**.`<br>`.*.` | DEC | Decrement A | A = A - 1 |
| `*.*`<br>`.*.`<br>`*.*` | SWAP | Exchange A and B | A <-> B |

### Stack Operations (New Sub-Menu)

| Sprite | Name | Description |
|--------|------|-------------|
| `.*.`<br>`.*.`<br>`***` | PUSH | Push A onto stack |
| `***`<br>`.*.`<br>`.*.` | POP | Pop stack into A |

Stack depth shown on Row 3 (up to 8 slots).

### Memory Operations (New Sub-Menu)

| Sprite | Name | Description |
|--------|------|-------------|
| `*..`<br>`**.`<br>`*..` | STO | Store A to memory[addr] |
| `..*`<br>`.**`<br>`..*` | RCL | Recall memory[addr] to A |

Memory address shown on Row 4 (0-7, selected before operation).

### Control Flow Operations (Program Mode)

| Sprite | Name | Description |
|--------|------|-------------|
| `*.*`<br>`***`<br>`*.*` | CMP | Compare A with B, set flags only |
| `.*.`<br>`*.*`<br>`.*.` | JMP | Unconditional jump to address |
| `*..`<br>`.*.`<br>`*..` | JZ | Jump if Zero flag set |
| `..*`<br>`.*.`<br>`..*` | JNZ | Jump if Zero flag clear |
| `*..`<br>`.*.`<br>`..*` | JC | Jump if Carry flag set |
| `..*`<br>`.*.`<br>`*..` | JNC | Jump if Carry flag clear |
| `***`<br>`***`<br>`***` | HLT | Halt program execution |

## Program Execution

### Program Storage
- 8 instruction slots (addresses 0-7)
- Each instruction: opcode + optional operand
- Row 4 shows program counter in run mode (fast blink on current instruction)

### Run Modes

| Mode | Description |
|------|-------------|
| RUN | Execute at full speed |
| STEP | Execute one instruction, pause |
| SLOW | Execute with visible delay between instructions |

### Debugging

| Feature | Description |
|---------|-------------|
| Breakpoint | Toggle breakpoint on instruction |
| Step | Execute single instruction |
| View Toggle | Switch between opcode display and register display |
| Memory Dump | Cycle through stack/memory contents |

## Mode Switching

### Enter Program Mode
From calculator mode, special chord sequence enters program mode.

### Enter Run Mode
From program mode, chord to start execution.

### Exit to Calculator
HLT instruction or special chord returns to calculator mode.

## Flag Behavior

All existing flag behavior preserved, plus:

| Operation | C | Z | S | O |
|-----------|---|---|---|---|
| INC | carry out | Y | Y | Y |
| DEC | borrow | Y | Y | Y |
| SWAP | - | - | - | - |
| CMP | borrow | Y | Y | Y |
| PUSH/POP | - | Y | Y | - |
| RCL | - | Y | Y | - |

## Visual Indicators

| Indicator | Location | Meaning |
|-----------|----------|---------|
| Stack depth | Row 3 | Number of items on stack (0-8 LEDs) |
| Memory addr | Row 4 | Current memory address selected |
| Program counter | Row 4 | Current instruction (fast blink in run mode) |
| Breakpoint | Row 4 | Slow blink indicates breakpoint set |

## Memory Map

| Address | Size | Purpose |
|---------|------|---------|
| 0x00-0x07 | 8 bytes | Shared memory (stack + direct access) |
| 0x08-0x0F | 8 bytes | Program storage (8 instructions) |

### Memory/Stack Layout

```
Memory slots (Row 3 indicator, left to right):
[0][1][2][3][4][5][6][7]
 ^-- Stack grows left to right (SP starts at 0)

Direct addressing can access any slot 0-7, including stack area.
```

Stack pointer increments on PUSH, decrements on POP.
- PUSH: mem[SP] = A, SP++
- POP: SP--, A = mem[SP]

Stack overflow if SP > 7, underflow if SP = 0 on POP.

## Use Cases (FSM Verification)

### UC1: Basic Calculator Operation (AND two numbers)

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | Power on | CALC_INPUT | 00000000 | [cursor]0000000 | - | STORE | Cursor blinks at MSB |
| 2 | Left, Left, Right... | CALC_INPUT | 00000000 | 11010000 | - | STORE | Entering first number |
| 3 | Chord | CALC_OP | 00000000 | 11010000 | - | STORE flash | Sprite flashes once |
| 4 | Right, Right | CALC_OP | 00000000 | 11010000 | - | AND | Navigate to AND |
| 5 | Chord | CALC_INPUT | 11010000 | [cursor]0000000 | - | AND blink→A flash | Execute: A=B, B cleared |
| 6 | Left, Left, Left, Left | CALC_INPUT | 11010000 | 11110000 | - | AND | Enter second number |
| 7 | Chord | CALC_OP | 11010000 | 11110000 | - | AND flash | |
| 8 | Chord | CALC_INPUT | 11010000 | [cursor]0000000 | - | AND blink→A flash | Execute: A = A AND B |

### UC2: Enter Program Mode

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (from CALC_INPUT) | CALC_INPUT | A value | [cursor] | - | current | |
| 2 | Long chord (2s) | PROG_SELECT | slot[0] | empty | [0] lit | PRG icon | Enter program mode |
| 3 | Right | PROG_SELECT | slot[1] | empty | [1] lit | PRG icon | Select slot 1 |
| 4 | Right | PROG_SELECT | slot[2] | empty | [2] lit | PRG icon | Select slot 2 |
| 5 | Chord | PROG_EDIT | slot[2] | [cursor]0000000 | [2] lit | current op | Edit slot 2 |

### UC3: Program an Instruction via Binary Entry

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (from PROG_EDIT) | PROG_EDIT | 00000000 | [cursor]0000000 | [2] lit | NOP | Editing slot 2 |
| 2 | Left, Left, Right... | PROG_EDIT | 00000000 | 00101000 | [2] lit | NOP | Enter opcode bits |
| 3 | Chord | PROG_EDIT | 00101000 | [cursor]0000000 | [2] lit | ADD | Latch to Row 0, decode sprite |
| 4 | Chord | PROG_SELECT | 00101000 | empty | [2] lit | PRG icon | Save, return to select |

### UC4: Program an Instruction via Menu Select

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (from PROG_EDIT) | PROG_EDIT | 00000000 | [cursor]0000000 | [2] lit | NOP | Editing slot 2 |
| 2 | Chord (immediate) | PROG_OP | 00000000 | 00000000 | [2] lit | STORE flash | Enter op menu (B empty) |
| 3 | Right, Right, Right | PROG_OP | 00000000 | 00000000 | [2] lit | NOT | Navigate to NOT |
| 4 | Chord | PROG_EDIT | [NOT bits] | [cursor]0000000 | [2] lit | NOT | Apply, back to edit |
| 5 | Chord | PROG_SELECT | [NOT bits] | empty | [2] lit | PRG icon | Save instruction |

### UC5: Enter Operand for Jump Instruction

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (select JMP via menu) | PROG_EDIT | [JMP bits] | [cursor]0000000 | [2] lit | JMP | JMP needs operand |
| 2 | Right, Right, Left | PROG_EDIT | [JMP bits] | 00000101 | [2] lit | JMP | Enter target addr (5) |
| 3 | Chord | PROG_EDIT | [JMP+5] | [cursor]0000000 | [2] lit | JMP | Merge operand into opcode |
| 4 | Chord | PROG_SELECT | [JMP+5] | empty | [2] lit | PRG icon | Save |

### UC6: Run Program

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (from PROG_SELECT) | PROG_SELECT | - | - | [0] lit | PRG icon | |
| 2 | Long chord | PROG_RUN | A value | B value | [0] blink fast | slot[0] op | PC=0, execute |
| 3 | (auto) | PROG_RUN | A updated | B value | [1] blink fast | slot[1] op | PC++, next instr |
| 4 | (HLT executed) | PROG_SELECT | A final | B final | [PC] lit | PRG icon | Halt, back to select |

### UC7: Step Through Program

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (from PROG_SELECT) | PROG_SELECT | - | - | [0] lit | PRG icon | |
| 2 | Chord | PROG_STEP | A value | B value | [0] blink slow | slot[0] op | Step mode, PC=0 |
| 3 | Right | PROG_STEP | A updated | B value | [1] blink slow | slot[1] op | Execute 1, advance |
| 4 | Right | PROG_STEP | A updated | B value | [2] blink slow | slot[2] op | Execute 1, advance |
| 5 | Chord | PROG_SELECT | A current | B current | [2] lit | PRG icon | Exit step mode |

### UC8: Exit Program Mode

| Step | User Action | State | Row 0 | Row 1 | Row 4 | Sprite | Notes |
|------|-------------|-------|-------|-------|-------|--------|-------|
| 1 | (from PROG_SELECT) | PROG_SELECT | - | - | [slot] lit | PRG icon | |
| 2 | Long chord (2s) | CALC_INPUT | A value | [cursor]0000000 | - | STORE | Return to calculator |

## State Machine Summary

```
CALC_INPUT ──chord──> CALC_OP ──chord──> CALC_INPUT (execute)
     │                    │
     │ long chord         │ left/right (navigate ops)
     v                    │
PROG_SELECT <────────────┘
     │
     ├──chord──> PROG_EDIT ──chord(empty B)──> PROG_OP
     │               │                              │
     │               │ chord (B has data)           │ chord
     │               │ (latch to Row 0)             v
     │               └<─────────────────────────────┘
     │
     ├──long chord──> PROG_RUN ──HLT──> PROG_SELECT
     │
     ├──chord──> PROG_STEP ──chord──> PROG_SELECT
     │               │
     │               └──right──> (execute one, advance)
     │
     └──long chord──> CALC_INPUT
```



### Phase 1: Enhanced Calculator
- Add INC, DEC, SWAP to main menu
- Implement stack with PUSH/POP
- Add stack depth indicator on Row 3

### Phase 2: Memory Operations
- Implement STO/RCL
- Add memory address indicator on Row 4
- Memory address selection UI

### Phase 3: Program Mode
- Program entry/edit mode
- Instruction storage
- Basic control flow (JMP, HLT)

### Phase 4: Conditional Execution
- CMP instruction
- Conditional jumps (JZ, JNZ, JC, JNC)
- Flag-based branching

### Phase 5: Debugging
- Run/Step/Slow modes
- Breakpoints
- Register/opcode view toggle
- Memory dump command
