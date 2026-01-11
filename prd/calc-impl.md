# DOTcalc Implementation Plan v0.1

## Project Structure

```
DOTcalc/
├── DOTcalc.ino              # Main implementation
├── DOTplatform/             # Git submodule
├── prd/
│   ├── calc-spec.md         # Specification
│   └── calc-impl.md         # This file
└── README.md
```

## Dependencies

- DOTplatform library (git submodule)
- ATtiny85 target with MAX7219 LED driver

## State Machine

```
┌─────────────┐    chord     ┌─────────────────┐    chord     ┌─────────────┐
│ INPUT_MODE  │ ──────────► │ OPERATION_MODE  │ ──────────► │  (execute)  │
│ (edit B)    │              │ (select op)     │              │  result→A   │
└─────────────┘              └─────────────────┘              └──────┬──────┘
      ▲                                                              │
      └──────────────────────────────────────────────────────────────┘
                              (auto return, B cleared)
```

**States:**
```cpp
#define STATE_INPUT      0   // Editing Register B
#define STATE_OPERATION  1   // Selecting operation
```

## Data Structures

### Registers
```cpp
uint8_t regA = 0;           // Register A (8 bits)
uint8_t regB = 0;           // Register B (8 bits)
```

### Cursor State
```cpp
uint8_t cursorPos = 0;      // 0-7, bit position in B (0 = MSB/leftmost)
bool cursorVisible = true;  // Blink state
uint32_t lastBlinkTime = 0;
const uint16_t BLINK_INTERVAL = 250;  // ms
```

### Operation State
```cpp
#define OP_STORE  0
#define OP_AND    1
#define OP_OR     2
#define OP_NOT    3
#define OP_SHL    4
#define OP_SHR    5
#define OP_COUNT  6

uint8_t currentOp = OP_STORE;
```

## Display Layout

```
Row 0: Register A [bit7 bit6 bit5 bit4 bit3 bit2 bit1 bit0]
Row 1: Register B [bit7 bit6 bit5 bit4 bit3 bit2 bit1 bit0] + cursor
Row 2: (spacer)
Row 3: (spacer)
Row 4: ─┐
Row 5:  │ Operation sprite (3x3 centered, cols 2-4)
Row 6:  │
Row 7: ─┘
```

## Operation Sprites

Stored in PROGMEM, 3x3 bitmaps centered at columns 2-4 (rows 5-7):

```cpp
// Sprite format: 3 bytes, one per row, bits 2-4 used
const uint8_t SPRITES[][3] PROGMEM = {
  // STORE (arrow down): .*.  .*.  ***
  { 0b00010000, 0b00010000, 0b00111000 },

  // AND: .*.  *.*  *.*
  { 0b00010000, 0b00101000, 0b00101000 },

  // OR: *.*  *.*  .*.
  { 0b00101000, 0b00101000, 0b00010000 },

  // NOT: ***  ...  ...
  { 0b00111000, 0b00000000, 0b00000000 },

  // SHL (arrow left): .*.  **.  .*.
  { 0b00010000, 0b00110000, 0b00010000 },

  // SHR (arrow right): .*.  .**  .*.
  { 0b00010000, 0b00011000, 0b00010000 },
};
```

## Input Handling

### INPUT_MODE

| Button | Action |
|--------|--------|
| Left (released) | Set current bit to 1, advance cursor right |
| Right (released) | Set current bit to 0, advance cursor right |
| Chord (pressed) | Latch B value, transition to OPERATION_MODE |

```cpp
void handleInputMode() {
  if (Dot.input.released(BTN_LEFT)) {
    setBit(cursorPos, 1);
    advanceCursor();
  }
  if (Dot.input.released(BTN_RIGHT)) {
    setBit(cursorPos, 0);
    advanceCursor();
  }
  if (Dot.input.pressed(BTN_CHORD)) {
    state = STATE_OPERATION;
  }
}

void setBit(uint8_t pos, uint8_t value) {
  uint8_t mask = 0x80 >> pos;  // MSB is pos 0
  if (value) {
    regB |= mask;
  } else {
    regB &= ~mask;
  }
}

void advanceCursor() {
  cursorPos = (cursorPos + 1) % 8;  // Wrap to MSB after LSB
}
```

### OPERATION_MODE

| Button | Action |
|--------|--------|
| Left (released) | Previous operation (wrap) |
| Right (released) | Next operation (wrap) |
| Chord (pressed) | Execute operation, return to INPUT_MODE |

```cpp
void handleOperationMode() {
  if (Dot.input.released(BTN_LEFT)) {
    currentOp = (currentOp + OP_COUNT - 1) % OP_COUNT;
  }
  if (Dot.input.released(BTN_RIGHT)) {
    currentOp = (currentOp + 1) % OP_COUNT;
  }
  if (Dot.input.pressed(BTN_CHORD)) {
    executeOperation();
    regB = 0;
    cursorPos = 0;
    state = STATE_INPUT;
  }
}
```

## Operation Execution

```cpp
void executeOperation() {
  switch (currentOp) {
    case OP_STORE:
      regA = regB;
      break;
    case OP_AND:
      regA = regA & regB;
      break;
    case OP_OR:
      regA = regA | regB;
      break;
    case OP_NOT:
      regA = ~regA;        // Unary: operates on A only
      break;
    case OP_SHL:
      regA = regA << 1;    // Unary: operates on A only
      break;
    case OP_SHR:
      regA = regA >> 1;    // Unary: operates on A only
      break;
  }
}
```

## Rendering

```cpp
void render() {
  Dot.display.clear();

  // Row 0: Register A
  for (uint8_t i = 0; i < 8; i++) {
    if (regA & (0x80 >> i)) {
      Dot.display.setPixel(i, 0, ON);
    }
  }

  // Row 1: Register B with cursor
  for (uint8_t i = 0; i < 8; i++) {
    bool bitSet = regB & (0x80 >> i);
    bool isCursor = (state == STATE_INPUT && i == cursorPos);

    if (isCursor) {
      // Blink: invert pixel state when cursor visible
      if (cursorVisible) {
        Dot.display.setPixel(i, 1, bitSet ? OFF : ON);
      } else {
        Dot.display.setPixel(i, 1, bitSet ? ON : OFF);
      }
    } else {
      Dot.display.setPixel(i, 1, bitSet ? ON : OFF);
    }
  }

  // Rows 5-7: Operation sprite (only in OPERATION_MODE or always?)
  drawOperationSprite();

  Dot.display.show();
}

void drawOperationSprite() {
  for (uint8_t row = 0; row < 3; row++) {
    uint8_t spriteRow = pgm_read_byte(&SPRITES[currentOp][row]);
    for (uint8_t col = 0; col < 8; col++) {
      if (spriteRow & (0x80 >> col)) {
        Dot.display.setPixel(col, 5 + row, ON);
      }
    }
  }
}
```

## Cursor Blinking

```cpp
void updateBlink() {
  uint32_t now = millis();
  if (now - lastBlinkTime >= BLINK_INTERVAL) {
    lastBlinkTime = now;
    cursorVisible = !cursorVisible;
  }
}
```

## Main Loop

```cpp
#include <DotPlatform.h>

void setup() {
  Dot.begin();
}

void loop() {
  Dot.update();
  updateBlink();

  switch (state) {
    case STATE_INPUT:
      handleInputMode();
      break;
    case STATE_OPERATION:
      handleOperationMode();
      break;
  }

  render();
  Dot.waitFrame(30);  // 30 FPS
}
```

## Memory Estimate

| Variable | Size |
|----------|------|
| regA, regB | 2 bytes |
| cursorPos, cursorVisible | 2 bytes |
| currentOp, state | 2 bytes |
| lastBlinkTime | 4 bytes |
| SPRITES (PROGMEM) | 18 bytes (flash) |
| **Total RAM** | ~10 bytes |

Well within ATtiny85's 512-byte RAM limit.

## Implementation Steps

1. Create `DOTcalc.ino` with basic structure
2. Add DOTplatform as git submodule
3. Implement state machine skeleton
4. Add register display (rows 0-1)
5. Add cursor blinking in INPUT_MODE
6. Add bit set/clear with left/right buttons
7. Add operation sprites and display
8. Add operation selection cycling
9. Implement all 6 operations
10. Test and refine

## Open Questions

1. Should operation sprite always be visible, or only in OPERATION_MODE?
2. Visual feedback when operation executes (flash?)
3. Should cursor blink faster/slower?
