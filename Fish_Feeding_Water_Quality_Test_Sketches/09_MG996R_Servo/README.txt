MG996R SERVO MOTOR
==================

Wiring:
  Servo signal (usually orange/yellow) -> ESP32 GPIO18
  Servo V+ (usually red)                -> separate regulated 5-6V supply +
  Servo GND (usually brown/black)       -> external supply GND

  ESP32 GND -> external servo supply GND

CRITICAL POWER NOTE:
  Do NOT power the MG996R from an ESP32 GPIO.
  Do NOT assume the ESP32 5V rail can supply the servo's peak/stall current.
  Use a separate regulated 5-6V supply sized for the servo's specified
  current. MG996R current demand can be high, especially under load.

Optional:
  A suitable electrolytic capacitor near the servo supply connection can
  help with brief current peaks. Observe capacitor polarity and voltage
  rating.

Library:
  Install "ESP32Servo".

Test:
  1. Disconnect the feeder linkage or remove mechanical load.
  2. Wire the servo and external supply with power disconnected.
  3. Join the external supply GND and ESP32 GND.
  4. Upload MG996R_Servo_Test.ino.
  5. The servo should move to 0, 90, and 180 degrees.

If the ESP32 resets, stop. Check the external supply capacity and ground.
Do not force the servo arm by hand while powered.
