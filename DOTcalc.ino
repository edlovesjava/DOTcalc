/**
 * DOTcalc v0.2
 * Binary calculator for DOTplatform 8x8 LED display
 *
 * Main menu: STORE, AND, OR, NOT, SHL, SHR, BOX (sub-menu)
 * Sub-menu: ADD, SUB, SET_C, CLR_C, BACK
 */

#include <DotPlatform.h>
#include <Arduino.h>

// States
#define STATE_INPUT      0
#define STATE_OPERATION  1

// Menu levels
#define MENU_MAIN  0
#define MENU_ARITH 1

// Main menu operations (bit ops)
#define OP_STORE  0
#define OP_AND    1
#define OP_OR     2
#define OP_NOT    3
#define OP_SHL    4
#define OP_SHR    5
#define OP_BOX    6  // Enter arithmetic sub-menu
#define OP_MAIN_COUNT 7

// Arithmetic sub-menu operations
#define OP_ADD    0
#define OP_SUB    1
#define OP_SET_C  2
#define OP_CLR_C  3
#define OP_BACK   4
#define OP_ARITH_COUNT 5

// Registers
uint8_t regA = 0;
uint8_t regB = 0;

// Flags (displayed on row 5, right to left)
bool flagC = false;  // Carry (col 0, far right)
bool flagZ = false;  // Zero (col 1)
bool flagS = false;  // Sign (col 2)
bool flagO = false;  // Overflow (col 3)

// State
uint8_t state = STATE_INPUT;
uint8_t menuLevel = MENU_MAIN;
uint8_t mainOp = OP_STORE;
uint8_t arithOp = OP_ADD;

// Cursor (0 = MSB/leftmost, 7 = LSB/rightmost)
uint8_t cursorPos = 0;
bool cursorVisible = true;
uint32_t lastBlinkTime = 0;
const uint16_t BLINK_INTERVAL = 250;

// Main menu sprites (3 rows each, left-justified)
// Bits 7,6,5 are columns 0,1,2 on display (after flip)
const uint8_t SPRITES_MAIN[][3] PROGMEM = {
  // STORE (arrow down): .*.  .*.  ***
  { 0b01000000, 0b01000000, 0b11100000 },

  // AND: .*.  *.*  *.*
  { 0b01000000, 0b10100000, 0b10100000 },

  // OR: *.*  *.*  .*.
  { 0b10100000, 0b10100000, 0b01000000 },

  // NOT: ***  ...  ...
  { 0b11100000, 0b00000000, 0b00000000 },

  // SHL (arrow left): .*.  **.  .*.
  { 0b01000000, 0b11000000, 0b01000000 },

  // SHR (arrow right): .*.  .**  .*.
  { 0b01000000, 0b01100000, 0b01000000 },

  // BOX (sub-menu): ***  *.*  ***
  { 0b11100000, 0b10100000, 0b11100000 },
};

// Arithmetic sub-menu sprites
const uint8_t SPRITES_ARITH[][3] PROGMEM = {
  // ADD (plus): .*.  ***  .*.
  { 0b01000000, 0b11100000, 0b01000000 },

  // SUB (minus): ...  ***  ...
  { 0b00000000, 0b11100000, 0b00000000 },

  // SET_C (C shape): .**  *..  .**
  { 0b01100000, 0b10000000, 0b01100000 },

  // CLR_C (backwards C): **.  ..*  **.
  { 0b11000000, 0b00100000, 0b11000000 },

  // BACK (arrow up): ***  .*.  .*.
  { 0b11100000, 0b01000000, 0b01000000 },
};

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
  Dot.waitFrame(30);
}

// --- Cursor Blinking ---

void updateBlink() {
  uint32_t now = millis();
  if (now - lastBlinkTime >= BLINK_INTERVAL) {
    lastBlinkTime = now;
    cursorVisible = !cursorVisible;
  }
}

// --- Input Mode ---

void handleInputMode() {
  // Chord release -> go to operation mode
  if (Dot.input.released(BTN_CHORD)) {
    // Flash sprite once to indicate mode change
    Dot.display.clear();
    renderRegister(regA, 0, false, 0);
    renderRegister(regB, 1, false, 0);
    Dot.display.show();
    delay(100);
    render();
    delay(100);

    state = STATE_OPERATION;
    return;
  }

  // Single button releases (library ignores these if it was a chord)
  if (Dot.input.released(BTN_LEFT)) {
    setBit(cursorPos, 1);
    advanceCursor();
  }
  if (Dot.input.released(BTN_RIGHT)) {
    setBit(cursorPos, 0);
    advanceCursor();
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
  cursorPos = (cursorPos + 1) % 8;
}

// --- Operation Mode ---

void handleOperationMode() {
  // Chord release -> execute operation or navigate menu
  if (Dot.input.released(BTN_CHORD)) {
    if (menuLevel == MENU_MAIN) {
      if (mainOp == OP_BOX) {
        // Enter sub-menu
        menuLevel = MENU_ARITH;
        arithOp = OP_ADD;
      } else {
        animateExecution();
        state = STATE_INPUT;
      }
    } else {
      // Arithmetic sub-menu
      if (arithOp == OP_BACK) {
        // Return to main menu
        menuLevel = MENU_MAIN;
      } else {
        animateExecution();
        state = STATE_INPUT;
      }
    }
    return;
  }

  // Single button releases - cycle operations
  if (menuLevel == MENU_MAIN) {
    if (Dot.input.released(BTN_LEFT)) {
      mainOp = (mainOp + OP_MAIN_COUNT - 1) % OP_MAIN_COUNT;
    }
    if (Dot.input.released(BTN_RIGHT)) {
      mainOp = (mainOp + 1) % OP_MAIN_COUNT;
    }
  } else {
    if (Dot.input.released(BTN_LEFT)) {
      arithOp = (arithOp + OP_ARITH_COUNT - 1) % OP_ARITH_COUNT;
    }
    if (Dot.input.released(BTN_RIGHT)) {
      arithOp = (arithOp + 1) % OP_ARITH_COUNT;
    }
  }
}

void updateFlags() {
  flagZ = (regA == 0);
  flagS = (regA & 0x80) != 0;
}

void executeMainOp() {
  uint8_t oldA = regA;

  switch (mainOp) {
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
      regA = ~regA;
      break;
    case OP_SHL:
      flagC = (regA & 0x80) != 0;  // MSB shifts into carry
      regA = regA << 1;
      break;
    case OP_SHR:
      flagC = (regA & 0x01) != 0;  // LSB shifts into carry
      regA = regA >> 1;
      break;
  }

  updateFlags();
  flagO = false;  // No overflow for bit operations
}

void executeArithOp() {
  uint8_t oldA = regA;
  uint16_t result;

  switch (arithOp) {
    case OP_ADD:
      result = regA + regB + (flagC ? 1 : 0);
      regA = result & 0xFF;
      flagC = (result > 0xFF);
      // Overflow: positive + positive = negative, or negative + negative = positive
      flagO = ((~(oldA ^ regB) & (oldA ^ regA)) & 0x80) != 0;
      updateFlags();
      break;
    case OP_SUB:
      result = regA - regB - (flagC ? 1 : 0);
      regA = result & 0xFF;
      flagC = (result > 0xFF);  // Borrow
      // Overflow: positive - negative = negative, or negative - positive = positive
      flagO = (((oldA ^ regB) & (oldA ^ regA)) & 0x80) != 0;
      updateFlags();
      break;
    case OP_SET_C:
      flagC = true;
      break;
    case OP_CLR_C:
      flagC = false;
      break;
  }
}

// --- Rendering ---

void render() {
  Dot.display.clear();

  // Row 0: Register A
  renderRegister(regA, 0, false, 0);

  // Row 1: Register B with cursor
  renderRegister(regB, 1, state == STATE_INPUT, cursorPos);

  // Rows 5-7: Operation sprite
  drawOperationSprite();

  Dot.display.show();
}

void renderRegister(uint8_t reg, uint8_t row, bool showCursor, uint8_t cursorCol) {
  for (uint8_t i = 0; i < 8; i++) {
    bool bitSet = reg & (0x80 >> i);
    bool isCursor = showCursor && (i == cursorCol);
    uint8_t col = 7 - i;  // Flip: MSB (i=0) displays at column 7 (left)

    if (isCursor) {
      // Cursor blinks: show inverse of bit when visible
      if (cursorVisible) {
        Dot.display.setPixel(col, row, !bitSet);
      } else {
        Dot.display.setPixel(col, row, bitSet);
      }
    } else {
      Dot.display.setPixel(col, row, bitSet);
    }
  }
}

void drawOperationSprite() {
  const uint8_t* sprite;
  if (menuLevel == MENU_MAIN) {
    sprite = SPRITES_MAIN[mainOp];
  } else {
    sprite = SPRITES_ARITH[arithOp];
  }

  for (uint8_t row = 0; row < 3; row++) {
    uint8_t spriteRow = pgm_read_byte(&sprite[row]);
    for (uint8_t i = 0; i < 8; i++) {
      if (spriteRow & (0x80 >> i)) {
        Dot.display.setPixel(7 - i, 5 + row, ON);  // Flip columns
      }
    }
  }

  // Show flags on row 5 (right to left: C, Z, S, O)
  // Flags on right side, sprite on left side - they don't overlap
  if (flagC) Dot.display.setPixel(0, 5, ON);  // Carry - far right
  if (flagZ) Dot.display.setPixel(1, 5, ON);  // Zero
  if (flagS) Dot.display.setPixel(2, 5, ON);  // Sign
  if (flagO) Dot.display.setPixel(3, 5, ON);  // Overflow
}

// --- Animation ---

void animateExecution() {
  const uint8_t BLINK_COUNT = 3;
  const uint16_t BLINK_MS = 100;

  // Phase 1: Blink operation sprite
  for (uint8_t i = 0; i < BLINK_COUNT; i++) {
    // Sprite off
    Dot.display.clear();
    renderRegister(regA, 0, false, 0);
    renderRegister(regB, 1, false, 0);
    Dot.display.show();
    delay(BLINK_MS);

    // Sprite on
    render();
    delay(BLINK_MS);
  }

  // Execute the operation now
  if (menuLevel == MENU_MAIN) {
    executeMainOp();
  } else {
    executeArithOp();
  }

  // Phase 2: Flash register A with new value
  for (uint8_t i = 0; i < BLINK_COUNT; i++) {
    // A off
    Dot.display.clear();
    renderRegister(regB, 1, false, 0);
    drawOperationSprite();
    Dot.display.show();
    delay(BLINK_MS);

    // A on with new value
    Dot.display.clear();
    renderRegister(regA, 0, false, 0);
    renderRegister(regB, 1, false, 0);
    drawOperationSprite();
    Dot.display.show();
    delay(BLINK_MS);
  }

  // Clear B and reset for next input
  regB = 0;
  cursorPos = 0;
}
