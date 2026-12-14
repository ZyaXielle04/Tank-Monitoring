AUTOMATIC FISH FEEDING AND WATER QUALITY MONITORING
Individual Component Test Sketches and Wiring Notes
===================================================

PACKAGE CONTENTS
----------------
Each numbered folder contains:
  - One Arduino IDE sketch (.ino)
  - One README.txt with wiring, dependencies, and test instructions

TEST STATUS (based on the latest project updates)
--------------------------------------------------
ALREADY TESTED
  [x] ESP32S NodeMCU basic operation / sketch upload
  [x] 4x4 membrane keypad
  [x] 16x2 I2C LCD
  [x] DS3231 RTC
  [x] DS18B20 temperature sensor
  [x] Water-level sensor
  [x] Turbidity sensor (3.3V supply and the user's tested analog divider)
  [x] pH sensor response and calibration
  [x] 3S BMS
  [x] XL4015 buck converter
  [x] Complete power system

NOT YET CONFIRMED AS TESTED
  [ ] MG996R servo motor and feeder mechanism
  [ ] MOSFET module 1
  [ ] MOSFET module 2
  [ ] 12V peristaltic pump through MOSFET
  [ ] Full integrated system / simultaneous-load test

REMOVED FROM THIS PROJECT
  - Waterproof ultrasonic sensor

KNOWN PIN ASSIGNMENTS
---------------------
I2C LCD / DS3231:
  SDA = GPIO21
  SCL = GPIO22
  LCD address = 0x27

Keypad (preserve this tested physical mapping):
  Row pins = {32, 33, 25, 26}
  Col pins = {27, 14, 13, 15}
  Key map:
    {'1','4','7','*'}
    {'2','5','8','0'}
    {'3','6','9','#'}
    {'A','B','C','D'}

DS18B20:
  Data = GPIO4
  4.7k ohm pull-up from DATA to 3.3V

Water-level sensor:
  Signal = GPIO34
  Previously observed: dry = 0, wet = 4095 (your particular sensor/setup)

Turbidity sensor:
  Analog signal = GPIO35 through the analog divider already tested on your bench
  Sensor supply = 3.3V
  IMPORTANT: The exact resistor values/topology of your existing divider were not
  recorded in the project notes. Keep the known-working divider unchanged and
  verify the voltage at GPIO35 never exceeds the ESP32 ADC input limit.

pH sensor:
  + (red) = 3.3V
  - (black) = GND
  A (blue) = GPIO39
  Calibration has been reported as tested and working. The calibration slope /
  offset values were not included in the available project notes, so the pH
  monitor sketch reports raw ADC and voltage only; do not invent coefficients.

Servo:
  Signal = GPIO18
  Use a separate regulated 5-6V supply sized for the servo's peak/stall current.
  Join external supply GND to ESP32 GND.
  Never power an MG996R from an ESP32 GPIO. Do not assume the ESP32 5V rail can
  supply the servo current.

MOSFET test outputs:
  Module 1 control = GPIO19
  Module 2 control = GPIO23
  Module terminal names vary by module. Follow the labels printed on your actual
  board. Do not assume a generic terminal layout.

12V pump:
  Control = GPIO19 through a correctly rated MOSFET driver
  Pump power = separate 12V supply / the project's protected 12V rail
  ESP32 and driver grounds must be common.
  Add a correctly rated flyback diode across the pump if the driver does not
  already include suitable inductive-load protection.

POWER SAFETY
-------------
- Never connect the 3S battery pack voltage directly to an ESP32 pin.
- The BMS P+ and P- output feed the buck converter input, as verified in the
  project's power arrangement.
- Set and measure the XL4015 output before connecting it to the ESP32.
- Connect the regulated 5V output only to the board's confirmed 5V/VIN input.
- Do not connect the pump or servo motor power through an ESP32 GPIO.
- Disconnect power before changing wiring.
- For motor tests, secure the pump and tubing and keep liquids away from exposed
  electronics.
- Stop immediately if a module, wire, battery, or connector becomes hot, smells
  abnormal, or behaves unexpectedly.

ARDUINO LIBRARIES
-----------------
Install these through Arduino IDE Library Manager where needed:
  - Keypad
  - LiquidCrystal_I2C (a compatible library supporting lcd.init())
  - RTClib by Adafruit
  - OneWire
  - DallasTemperature
  - ESP32Servo

The ESP32 board package must also be installed in Arduino IDE.

HOW TO USE
----------
1. Open the folder for the component you want to test.
2. Open the .ino file with the same name as the folder's sketch.
3. Install the library listed in that folder's README.txt.
4. Wire the component with power disconnected.
5. Check polarity and pin labels before powering.
6. Upload the sketch and follow its README instructions.

These are individual bench-test sketches. They are not yet a complete integrated
firmware for the whole aquarium system.
