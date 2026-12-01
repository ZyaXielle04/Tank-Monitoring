# Project Structure

Recommended folder layout:

```text
Automatic Fish Feeding and Water Quality Monitoring System/
├── README.md
├── docs/
│   ├── dashboard-features.md
│   ├── esp32-firmware-plan.md
│   ├── firebase-schema.md
│   ├── hardware-overview.md
│   ├── milestone-plan.md
│   ├── project-structure.md
│   ├── safety-considerations.md
│   ├── software-overview.md
│   ├── testing-checklist.md
│   └── wiring-notes.md
├── firebase/
│   └── realtime-database-schema.json
├── firmware/
│   └── esp32/
├── dashboard/
│   ├── public/
│   └── src/
├── hardware/
│   ├── wiring/
│   └── calibration/
├── tests/
│   ├── firmware/
│   └── dashboard/
└── assets/
```

## Folder Purpose

| Folder | Purpose |
| --- | --- |
| `docs/` | Planning, design notes, safety notes, and project documentation. |
| `firebase/` | Firebase Realtime Database schema examples and rules planning. |
| `firmware/esp32/` | Arduino IDE ESP32 firmware source files. |
| `dashboard/` | HTML, CSS, and JavaScript dashboard files. |
| `hardware/wiring/` | Pin maps, circuit diagrams, and wiring references. |
| `hardware/calibration/` | Sensor calibration notes and recorded calibration values. |
| `tests/` | Manual and automated test notes for firmware and dashboard behavior. |
| `assets/` | Images, diagrams, screenshots, and presentation assets. |

