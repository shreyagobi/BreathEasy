# BreatheEasy: poor air-quality prediction with TinyML

Predicts poor air-quality hours from gas-sensor readings and triggers a ventilation alert.
Course MAI524B-5 (Tiny ML), TinyThink Sprint project.

## Project layout

```
breatheeasy/
├── data/AirQualityUCI.csv              ← you add this (UCI Air Quality dataset)
├── notebook/BreatheEasy.ipynb          ← full pipeline: data → model → TFLite → C header
├── models/
│   ├── breatheeasy_float32.tflite      ← created by the notebook
│   ├── breatheeasy_int8.tflite         ← created by the notebook (deployed version)
│   └── metrics.json                    ← created by the notebook (numbers for slides/viva)
├── firmware/BreatheEasy/
│   ├── BreatheEasy.ino                 ← ESP32 TensorFlow Lite Micro firmware (replay mode)
│   └── model_data.h                    ← created by the notebook (model + replay windows)
└── requirements.txt
```

## 1. Set up the environment

```bash
python -m venv .venv
source .venv/bin/activate           # Windows: .venv\Scripts\activate
pip install -r requirements.txt
```

## 2. Add the dataset

Download the UCI Air Quality dataset (`AirQualityUCI.csv`) from the UCI Machine Learning Repository and place it at `data/AirQualityUCI.csv`. Acknowledge the source: S. De Vito et al., 2008.

## 3. Run the notebook

```bash
cd notebook
jupyter notebook BreatheEasy.ipynb        # Run All
```

Running all cells regenerates everything in `models/` and `firmware/BreatheEasy/model_data.h`. The notebook sets the alert threshold on validation data, reports test metrics, and exports the replay windows. Outputs will be empty until you run it.

Overrides, if needed: `BREATHEEASY_CSV` (dataset path) and `BREATHEEASY_ROOT` (project root).

## 4. Flash the ESP32 (replay mode)

1. Arduino IDE → Library Manager → install **TensorFlowLite_ESP32**.
2. Board: **ESP32 Dev Module**. Open `firmware/BreatheEasy/BreatheEasy.ino`.
3. Upload, then open the Serial Monitor at 115200 baud.
4. The board replays 200 test windows (one per second) and prints one CSV line per window. At the end it prints the on-device accuracy, which should match the notebook's `expected on-device accuracy`.

If the board is unavailable, state at the start of the demo that deployment is shown through an approved simulation, and show the Serial output from the same replay.

## Design choices (for the viva)

| Choice | Reason |
|---|---|
| Inputs: 6 hours × 7 channels (5 metal-oxide sensors, T, RH) | Sensor-only inputs can run on a microcontroller. Reference analyser columns are used only for labels. |
| Label: CO(GT) at t+1 above 2.5 mg/m³ | One-hour-ahead warning. The threshold is a stated, adjustable choice. |
| Chronological 70/15/15 split | Random splits leak information through overlapping windows. |
| MLP 32-16-1, 1,921 parameters | Fits in ESP32 SRAM with room to spare. |
| Threshold chosen on validation: recall ≥ 0.90, then max precision | Missed poor-air hours are the costliest error. |
| Full-int8 model | Smaller and integer-only, so no float conversion on the board. |
| Alert needs 2 consecutive hits; clears 0.10 below threshold | Prevents flicker and repeated alarms. |

## Known limits (state these in the viva)

- The dataset is outdoor urban air, not indoor hostel air. Results are a proxy until indoor data is collected.
- The model was trained on research-grade metal-oxide sensor channels (PT08.*). A cheap gas module will drift and needs calibration, so live accuracy will differ.
- Replay mode checks the model on the board, not the live sensing loop.
- Latency in the notebook is measured on the PC. Device latency comes from the Serial output.

## Laptop demo (no hardware)

```bash
python demo/make_demo.py      # runs the int8 model on the 200 replay windows
open demo/breatheeasy_demo.html   # or double-click it in any browser
```

The page replays the windows at 1, 2.5 or 6.7 per second. It shows a large "VENTILATE NOW" banner when the alert fires, mirrors the LED and buzzer state, and logs each alert. The Python step applies the same alert logic as the firmware, and the accuracy it prints matches the notebook's expected value. Use this as the on-screen action in the demo, and state at the start that sensor input is replayed.
