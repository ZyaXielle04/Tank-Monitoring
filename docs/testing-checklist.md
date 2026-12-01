# Testing Checklist

## Component Tests

- [ ] ESP32 powers on from USB.
- [ ] ESP32 powers on from 5V buck output.
- [ ] XL4015 output is adjusted to 5V before connecting electronics.
- [ ] WiFi connects successfully.
- [ ] Firebase read/write test succeeds.
- [ ] DS3231 returns correct date/time.
- [ ] LCD displays startup text.
- [ ] Keypad reads every key correctly.
- [ ] Feeder servo opens and closes reliably.
- [ ] pH sensor reads known calibration solutions.
- [ ] Turbidity sensor reads clear and cloudy water samples.
- [ ] DS18B20 reads stable temperature.
- [ ] Food level sensor returns repeatable distance/percentage.
- [ ] pH solution level sensor works.
- [ ] Turbidity solution level sensor works.
- [ ] Battery voltage reading is within expected tolerance.
- [ ] Pump or dosing servo activates only for commanded duration.

## Firmware Behavior Tests

- [ ] User can enter schedule time using keypad digits.
- [ ] `A` sets AM.
- [ ] `B` sets PM.
- [ ] `C` clears current input.
- [ ] `D` saves valid schedule.
- [ ] Invalid schedule is rejected.
- [ ] `*` triggers manual/emergency feed.
- [ ] First `#` asks for delete confirmation.
- [ ] Second `#` deletes all schedules.
- [ ] Any other key cancels delete-all.
- [ ] Scheduled feeding happens at correct RTC time.
- [ ] Feeding does not repeat continuously within the same minute.
- [ ] ESP32 continues local schedules if WiFi is disconnected.
- [ ] Firebase schedules sync after reconnection.
- [ ] Alerts update when readings cross thresholds.
- [ ] Hardware status updates when a component is unavailable.

## Dashboard Tests

- [ ] Live readings appear from Firebase.
- [ ] Dashboard shows stale/offline state if readings stop updating.
- [ ] Alerts display correctly for warning and danger states.
- [ ] Hardware status displays correctly.
- [ ] User can create a feeding schedule.
- [ ] User can edit a feeding schedule.
- [ ] User can disable a feeding schedule.
- [ ] User can delete a feeding schedule.
- [ ] Dashboard rejects invalid time input.
- [ ] Firebase write errors are shown to the user.

## Integration Tests

- [ ] ESP32 writes sensor data and dashboard displays it.
- [ ] Dashboard writes schedule and ESP32 follows it.
- [ ] Keypad-created schedule appears in Firebase or is reconciled with dashboard state.
- [ ] Manual feed is logged as an event.
- [ ] Scheduled feed is logged as an event.
- [ ] Alert state appears in dashboard within expected delay.
- [ ] Reboot does not cause repeated feeding.
- [ ] Low battery alert appears at configured threshold.
- [ ] Low food alert appears at configured threshold.
- [ ] Low solution alert appears at configured threshold.

## Dosing Tests

- [ ] Dosing is disabled by default.
- [ ] Pump/servo cannot run longer than maximum allowed duration.
- [ ] Cooldown blocks repeated dosing attempts.
- [ ] Daily limit blocks excess dosing.
- [ ] Low solution level blocks dosing.
- [ ] Every dosing action is logged.
- [ ] Dosing remains disabled until monitoring is stable.

