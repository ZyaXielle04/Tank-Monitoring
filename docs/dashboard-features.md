# Dashboard Feature List

## Main Views

| View | Features |
| --- | --- |
| Live Monitoring | pH, turbidity, temperature, food level, solution levels, battery level, and last update time. |
| Alerts | Warning cards, status labels, and alert/event log. |
| Feeding Schedules | List, add, edit, enable/disable, and delete feeding schedules. |
| Hardware Status | Feeder, pumps, sensors, RTC, WiFi, and Firebase connection status. |
| Settings | Alert thresholds, dosing enable switch, feed duration, and calibration values. |

## Live Reading Cards

Each reading card should show:

- Current value.
- Unit or percent.
- Status label.
- Last update timestamp.
- Clear visual state for normal, warning, danger, and offline values.

## Schedule Controls

Dashboard schedule input should support:

- 12-hour time format with AM/PM.
- Enable/disable toggle.
- Save button.
- Delete button.
- Validation to prevent empty or invalid times.
- Clear feedback when Firebase write succeeds or fails.

## Alert Display

Alerts replace SMS notifications. The dashboard should show:

- Current alert cards for active warnings.
- Alert log with timestamp and message.
- Hardware fault indicators.
- Clear "Normal" status when no alert is active.

## Recommended Dashboard Pages

1. `Dashboard`: live monitoring and active alerts.
2. `Schedules`: feeding schedule management.
3. `Hardware`: component health and connectivity.
4. `Settings`: thresholds, calibration, and dosing safety controls.

## Important UI Notes

- Keep status information easy to scan.
- Prioritize safety alerts over decorative visuals.
- Show stale data clearly if readings have not updated recently.
- Disable dosing controls by default until the system has passed monitoring tests.

