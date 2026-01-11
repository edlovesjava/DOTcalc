# DOTcalc

Binary calculator for the DOTplatform 8x8 LED display.

## Features

- Two 8-bit registers (A and B)
- Two-level menu system with 11 operations
- Four status flags: Carry, Zero, Sign, Overflow
- Chained operations (result stays in A)
- Visual feedback animations

## Display Layout

```
Row 0: Register A (8 bits, MSB on left)
Row 1: Register B (8 bits) + blinking cursor
Row 2-3: (spacer)
Row 4: Flags (right to left: C Z S O)
Row 5-7: Operation sprite (left-justified)
```

## Flags

| Position | Flag | Description |
|----------|------|-------------|
| Col 0 (right) | C | Carry/Borrow |
| Col 1 | Z | Zero (result is 0) |
| Col 2 | S | Sign (result is negative) |
| Col 3 | O | Overflow (signed overflow) |

## Controls

### Input Mode (editing Register B)
- **Left button**: Set bit to 1, advance cursor
- **Right button**: Set bit to 0, advance cursor
- **Both buttons (chord)**: Latch value, go to operation selection

### Operation Mode
- **Left button**: Previous operation
- **Right button**: Next operation
- **Both buttons (chord)**: Execute operation (or enter/exit sub-menu)

## Operations

### Main Menu (Bit Operations)

| Sprite | Op | Description | Formula |
|--------|-----|-------------|---------|
| arrow down | STORE | Copy B to A | A = B |
| ∧ shape | AND | Bitwise AND | A = A & B |
| ∨ shape | OR | Bitwise OR | A = A \| B |
| top bar | NOT | Bitwise NOT (unary) | A = ~A |
| left arrow | SHL | Shift left (unary) | A = A << 1 |
| right arrow | SHR | Shift right (unary) | A = A >> 1 |
| box | BOX | Enter arithmetic sub-menu | — |

### Arithmetic Sub-Menu

| Sprite | Op | Description | Formula |
|--------|-----|-------------|---------|
| plus | ADD | Add with carry | A = A + B + C |
| minus | SUB | Subtract with borrow | A = A - B - C |
| C | SET_C | Set carry flag | C = 1 |
| backwards C | CLR_C | Clear carry flag | C = 0 |
| arrow up | BACK | Return to main menu | — |

## Building

1. Clone with submodules: `git clone --recursive <repo>`
2. Open `DOTcalc.ino` in Arduino IDE
3. Install ATtiny85 board support
4. Upload to DOTplatform hardware

## Hardware

- ATtiny85 microcontroller
- MAX7219 LED driver
- 8x8 LED matrix
- 2 push buttons

See [DOTplatform](https://github.com/edlovesjava/DOTplatform) for hardware details.
