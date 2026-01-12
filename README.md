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
Row 0: [7][6][5][4][3][2][1][0]  Register A (accumulator)
Row 1: [7][6][5][4][3][2][1][0]  Register B (input) + cursor
Row 2: [ ][ ][ ][ ][ ][ ][ ][ ]  reserved)
Row 3: [ ][ ][ ][ ][ ][ ][ ][ ]  (reserved - stack depth)
Row 4: [ ][ ][ ][ ][ ][ ][ ][ ]  (reserved - memory addr)
Row 5: [*][ ][ ][ ][O][S][Z][C]  Sprite row 1 + Flag
Row 6: [*][*][ ][ ][ ][ ][ ][ ]  Operation sprite row 2
Row 7: [*][ ][ ][ ][ ][ ][ ][ ]  Operation sprite row 3
       LEFT                RIGHT
```

## Modes

### Input Mode
Edit register B one bit at a time. Cursor blinks at current position.

| Action | Button | Result |
|--------|--------|--------|
| Set bit to 1 | Left | Bit = 1, cursor advances right |
| Set bit to 0 | Right | Bit = 0, cursor advances right |
| Enter operation mode | Both (chord) | Latch B value, show operation sprite |

Cursor wraps from LSB (right) back to MSB (left).

### Operation Mode
Select and execute an operation. Sprite shows current selection.

| Action | Button | Result |
|--------|--------|--------|
| Previous operation | Left | Cycle backwards through menu |
| Next operation | Right | Cycle forwards through menu |
| Execute / Navigate | Both (chord) | Execute operation or enter/exit sub-menu |

## Operations

### Main Menu (Bit Operations)

| Sprite | Name | Description | Formula | Flags Updated |
|--------|------|-------------|---------|---------------|
| `.*.`<br>`.*.`<br>`***` | STORE | Copy B to A | A = B | Z, S |
| `.*.`<br>`*.*`<br>`*.*` | AND | Bitwise AND | A = A & B | Z, S |
| `*.*`<br>`*.*`<br>`.*.` | OR | Bitwise OR | A = A \| B | Z, S |
| `***`<br>`...`<br>`...` | NOT | Bitwise NOT | A = ~A | Z, S |
| `.*.`<br>`**.`<br>`.*.` | SHL | Shift left | A = A << 1 | C (from MSB), Z, S |
| `.*.`<br>`.**`<br>`.*.` | SHR | Shift right | A = A >> 1 | C (from LSB), Z, S |
| `***`<br>`*.*`<br>`***` | BOX | Enter arithmetic sub-menu | — | — |

### Arithmetic Sub-Menu

| Sprite | Name | Description | Formula | Flags Updated |
|--------|------|-------------|---------|---------------|
| `.*.`<br>`***`<br>`.*.` | ADD | Add with carry | A = A + B + C | C, Z, S, O |
| `...`<br>`***`<br>`...` | SUB | Subtract with borrow | A = A - B - C | C, Z, S, O |
| `.**`<br>`*..`<br>`.**` | SET_C | Set carry flag | C = 1 | C |
| `**.`<br>`..*`<br>`**.` | CLR_C | Clear carry flag | C = 0 | C |
| `***`<br>`.*.`<br>`.*.` | BACK | Return to main menu | — | — |

## Flags

Four status flags displayed on row 5 (right side, alongside sprite):

| Position | Flag | Name | Description |
|----------|------|------|-------------|
| Col 0 (right) | C | Carry | Set on unsigned overflow (ADD) or borrow (SUB). SHL/SHR shift bits into C. |
| Col 1 | Z | Zero | Set when result equals 0x00 |
| Col 2 | S | Sign | Set when result MSB is 1 (negative in signed representation) |
| Col 3 | O | Overflow | Set on signed overflow (ADD/SUB only) |

### Flag Behavior by Operation

| Operation | C | Z | S | O |
|-----------|---|---|---|---|
| STORE | - | Y | Y | - |
| AND | - | Y | Y | - |
| OR | - | Y | Y | - |
| NOT | - | Y | Y | - |
| SHL | MSB out | Y | Y | - |
| SHR | LSB out | Y | Y | - |
| ADD | carry out | Y | Y | Y |
| SUB | borrow | Y | Y | Y |
| SET_C | = 1 | - | - | - |
| CLR_C | = 0 | - | - | - |

## Visual Feedback

### Entering Operation Mode
When chording from input mode, the operation sprite flashes once (off then on) to indicate mode change.

### Executing an Operation
1. Operation sprite blinks 3 times
2. Operation executes (A updated)
3. Register A flashes 3 times showing new value
4. Register B clears, cursor appears at MSB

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
