# Wiring Notes

These notes are a planning reference. Confirm exact pin availability against the chosen ESP32 board before final wiring.

## Power Wiring

- Connect 3x 18650 cells in series through a 3S BMS.
- Charge the 3S pack only with an 12.6V Li-ion charger.
- Feed battery output into the XL4015 buck converter.
- Adjust XL4015 output to stable 5V before connecting electronics.
- Power ESP32 through VIN/5V pin if using a stable 5V rail.
- Use common ground for ESP32, sensors, servo, pumps, LCD, keypad, and battery system.
- Keep servo and pump power traces/wires thick enough for current draw.
- Add decoupling capacitors near servo/pump supply if voltage dips reset the ESP32.

## Signal Wiring Guidance

| Component | Signal Type | Notes |
| --- | --- | --- |
| DS3231 RTC | I2C | Shares SDA/SCL with LCD I2C module if addresses do not conflict. |
| 16x2 LCD + I2C | I2C | Confirm I2C address with scanner sketch. |
| DS18B20 | 1-Wire | Requires pull-up resistor on data line. |
| pH Sensor Module | Analog | Use an ESP32 ADC-capable pin. Calibrate carefully. |
| Turbidity Sensor | Analog | Use an ESP32 ADC-capable pin. Avoid noisy motor wires. |
| HC-SR04 | Digital trigger/echo | Echo may need level shifting depending on module output voltage. |
| Liquid Level Sensors | Analog or Digital | Depends on selected sensor type. |
| Servo | PWM | Use external 5V rail and common ground. |
| Pumps | Digital/PWM via driver | Do not drive pump directly from ESP32 pin. Use relay/MOSFET/driver module. |
| Keypad | Digital matrix | Requires multiple GPIO pins. Avoid boot-sensitive pins. |

## Suggested Pin Planning

Create the final pin map only after confirming the exact ESP32 board. Avoid pins that affect boot mode unless the circuit is designed carefully.

Reserve pins by function:

- I2C bus: RTC and LCD.
- ADC pins: pH, turbidity, liquid levels, battery monitor.
- PWM pins: feeder servo and optional dosing servos.
- Digital pins: keypad rows/columns, ultrasonic trigger/echo, pump drivers.

## Noise and Reliability

- Keep analog sensor wiring away from pump and servo power lines.
- Use stable sensor power and common ground.
- Mount sensors so they cannot be pulled loose during maintenance.
- Waterproof all tank-side connections.
- Use screw terminals or locking connectors for field reliability.


