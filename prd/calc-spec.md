# DOTcalc Specification

## Overview

A binary calculator for the DOTplatform 8x8 LED display. Performs operations on two 8-bit binary numbers with chained operation support.

## Operations

### Main Menu (Bit Operations)

| Operation | Description | Formula |
|-----------|-------------|---------|
| **STORE** | Store B to A | A = B |
| **AND** | Bitwise AND | A = A AND B |
| **OR** | Bitwise OR | A = A OR B |
| **NOT** | Bitwise NOT (unary) | A = NOT A |
| **SHL** | Shift Left (unary) | A = A << 1 |
| **SHR** | Shift Right (unary) | A = A >> 1 |
| **BOX** | Enter arithmetic sub-menu | (navigation) |

### Arithmetic Sub-Menu

| Operation | Description | Formula |
|-----------|-------------|---------|
| **ADD** | Add with carry | A = A + B + C |
| **SUB** | Subtract with borrow | A = A - B - C |
| **SET_C** | Set carry flag | C = 1 |
| **CLR_C** | Clear carry flag | C = 0 |
| **BACK** | Return to main menu | (navigation) |

## Display Layout

| Row | Content |
|-----|---------|
| 0   | Register A (8 bits) |
| 1   | Register B (8 bits) |
| 2   | (reserved) |
| 3   | (reserved - stack depth indicator) |
| 4   | (reserved - memory address indicator) |
| 5   | Flags (cols 0-3) + Operation sprite row 1 (cols 5-7) |
| 6   | Operation sprite row 2 |
| 7   | Operation sprite row 3 |

## Status Flags

Displayed on row 5 (right side), alongside operation sprite (left side).

| Flag | Column | Description | Set When |
|------|--------|-------------|----------|
| C | 0 (right) | Carry/Borrow | Arithmetic overflow or shift out |
| Z | 1 | Zero | Result is 0x00 |
| S | 2 | Sign | Result MSB is 1 (negative) |
| O | 3 | Overflow | Signed arithmetic overflow |

## Operation Sprites (3x3 left-justified)

### Main Menu

**STORE (arrow down):**
```
.*.
.*.
***
```

**AND:**
```
.*.
*.*
*.*
```

**OR:**
```
*.*
*.*
.*.
```

**NOT:**
```
***
...
...
```

**SHL (arrow left):**
```
.*.
**.
.*.
```

**SHR (arrow right):**
```
.*.
.**
.*.
```

**BOX (sub-menu):**
```
***
*.*
***
```

### Arithmetic Sub-Menu

**ADD (plus):**
```
.*.
***
.*.
```

**SUB (minus):**
```
...
***
...
```

**SET_C (C shape):**
```
.**
*..
.**
```

**CLR_C (backwards C):**
```
**.
..*
**.
```

**BACK (arrow up):**
```
***
.*.
.*.
```

## Input Modes

### 1. Binary Input Mode (Initial State)
- Register A: blank (all off initially)
- Register B: blinking cursor at MSB (leftmost, bit 7)
- **Left button**: Set current bit to 1, auto-advance right
- **Right button**: Clear current bit to 0, auto-advance right
- **Chord (both buttons)**: Latch value, proceed to operation selection
- Cursor wraps from LSB back to MSB
- User can chord immediately (B stays all zeros) to access unary operations on A

### 2. Operation Selection Mode
- **Left button**: Cycle to previous operation
- **Right button**: Cycle to next operation
- **Chord**: Execute operation

### 3. After Operation
- Result stored in Register A (enables chaining)
- Register B cleared
- Returns to Binary Input Mode with cursor on B

## Display Style
- Single color (green) for all LEDs
- Cursor indicated by blinking LED

## Operation Cycle Order

### Main Menu
STORE → AND → OR → NOT → SHL → SHR → BOX → (wraps to STORE)

### Arithmetic Sub-Menu
ADD → SUB → SET_C → CLR_C → BACK → (wraps to ADD)

## Future Enhancements
- **SWAP** - Exchange A and B registers
