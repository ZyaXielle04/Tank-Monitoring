4x4 MEMBRANE KEYPAD
===================

Wiring to ESP32:
  Keypad row 1 -> GPIO32
  Keypad row 2 -> GPIO33
  Keypad row 3 -> GPIO25
  Keypad row 4 -> GPIO26
  Keypad col 1 -> GPIO27
  Keypad col 2 -> GPIO14
  Keypad col 3 -> GPIO13
  Keypad col 4 -> GPIO15

IMPORTANT:
  The key map in the sketch is the unusual physical mapping already tested
  with your wiring. Do not replace it with the usual 123A/456B/789C/*0#D
  layout unless you physically rewire the keypad.

Library:
  Install "Keypad" by Mark Stanley and Alexander Brevig.

Test:
  1. Upload Keypad_Test.ino.
  2. Open Serial Monitor at 115200 baud.
  3. Press each key.
  4. Confirm the printed character matches the key pressed.
