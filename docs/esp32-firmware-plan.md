# ESP32 Firmware Plan

## Firmware Modules

| Module | Responsibility |
| --- | --- |
| WiFi Manager | Connect to WiFi and reconnect if disconnected. |
| Firebase Client | Read schedules and write sensor, alert, and status data. |
| RTC Manager | Read current time from DS3231 and preserve schedule timing offline. |
| Sensor Manager | Read pH, turbidity, temperature, food level, solution levels, and battery voltage. |
| Alert Manager | Compare readings against thresholds and update alert statuses. |
| Schedule Manager | Store, validate, sync, and execute feeding schedules. |
| Feeder Controller | Open and close feeder servo safely. |
| Dosing Controller | Optional pH/turbidity dosing with cooldowns and maximum limits. |
| LCD UI | Show local status, prompts, schedules, and confirmation messages. |
| Keypad Handler | Process numeric input and command keys. |
| Hardware Health Monitor | Detect sensor timeouts, servo/pump command failures, and connectivity issues. |

## Keypad Mapping

| Key | Action |
| --- | --- |
| `0`-`9` | Enter time digits. |
| `A` | Set AM. |
| `B` | Set PM. |
| `C` | Clear current input. |
| `D` | Save schedule. |
| `*` | Trigger manual/emergency feed. |
| `#` | Start delete-all schedules confirmation. |

## Delete-All Confirmation Flow

1. User presses `#`.
2. LCD shows: `Delete all? # = Yes, any key = No`
3. If user presses `#` again:
   - Delete all saved schedules.
   - LCD shows: `All schedules deleted`
   - Update Firebase schedule state if needed.
4. If user presses any other key:
   - Cancel deletion.
   - Keep schedules unchanged.

## Firmware Task Order

1. Set up ESP32 board support in Arduino IDE.
2. Confirm WiFi connection.
3. Connect ESP32 to Firebase.
4. Test DS3231 RTC.
5. Test DS18B20 temperature reading.
6. Test pH sensor with calibration solutions.
7. Test turbidity sensor with baseline water samples.
8. Test ultrasonic food level reading.
9. Test liquid level sensors.
10. Battery voltage and remaining charge monitoring are unavailable without additional sensing hardware.
11. Test LCD display.
12. Test keypad input.
13. Implement local schedule entry.
14. Implement delete-all confirmation.
15. Implement feeder servo movement.
16. Implement scheduled feeding logic.
17. Send sensor readings to Firebase.
18. Send alert states to Firebase.
19. Read dashboard schedules from Firebase.
20. Add hardware status monitoring.
21. Add optional dosing only after monitoring and alerts are stable.

## Firmware Safety Rules

- Never run a pump or servo indefinitely.
- Use maximum daily dosing limits.
- Use cooldown delays between dosing attempts.
- Re-read sensors after a waiting period before dosing again.
- Keep dosing disabled by default during early development.
- Continue feeding from local schedules if Firebase is unavailable.

