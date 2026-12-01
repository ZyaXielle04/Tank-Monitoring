# Firebase Realtime Database Schema

The Firebase schema should stay simple while the prototype is being built. Add history logs only after live values and schedules are stable.

## Suggested Structure

```json
{
  "sensorData": {
    "ph": 7.2,
    "turbidity": 120,
    "temperature": 28.5,
    "foodLevel": 75,
    "phSolutionLevel": 60,
    "turbiditySolutionLevel": 55,
    "lastUpdated": "2026-08-07T08:00:00+08:00"
  },
  "alerts": {
    "phStatus": "Normal",
    "turbidityStatus": "Normal",
    "temperatureStatus": "Normal",
    "foodStatus": "Normal",
    "phSolutionStatus": "Normal",
    "turbiditySolutionStatus": "Normal",
    "hardwareStatus": "Normal"
  },
  "schedules": {
    "schedule1": {
      "time": "08:00 AM",
      "enabled": true,
      "source": "dashboard"
    },
    "schedule2": {
      "time": "05:00 PM",
      "enabled": true,
      "source": "keypad"
    }
  },
  "hardwareStatus": {
    "feeder": "Working",
    "phPump": "Working",
    "turbidityPump": "Working",
    "sensors": "Online",
    "rtc": "Online",
    "wifi": "Connected"
  },
  "events": {
    "event1": {
      "type": "feed",
      "message": "Scheduled feeding completed",
      "timestamp": "2026-08-07T08:00:00+08:00"
    }
  }
}
```

## Data Guidelines

- Use percentage values from `0` to `100` for food, solution, and battery levels.
- Use consistent status strings: `Normal`, `Warning`, `Danger`, `Fault`, `Working`, `Offline`, `Online`, `Connected`, and `Disconnected`.
- Include timestamps for values that must be checked for freshness.
- Keep schedule IDs stable, such as `schedule1`, `schedule2`, or Firebase push IDs.
- Let ESP32 validate schedules before accepting them into local schedule memory.

## Alert Threshold Planning

| Reading | Normal Range | Warning Example | Danger Example |
| --- | --- | --- | --- |
| pH | 6.5 to 8.5 | 6.0 to 6.4 or 8.6 to 9.0 | below 6.0 or above 9.0 |
| Temperature | 24C to 30C | 22C to 23.9C or 30.1C to 32C | below 22C or above 32C |
| Turbidity | Project-specific | Above baseline limit | Above danger limit |
| Food Level | 30% to 100% | 15% to 29% | below 15% |
| Solution Level | 30% to 100% | 15% to 29% | below 15% |
| Battery Level | 30% to 100% | 15% to 29% | below 15% |

Thresholds must be calibrated for the actual fish species, tank size, sensor behavior, and water conditions.

