# BreatheEasy: air-quality alerts with TinyML

BreatheEasy is a TinyML prototype that predicts whether the next hour is likely to have poor air quality. It learns from recent gas-sensor readings, then raises a ventilation alert when its prediction is high enough. The project demonstrates the path from an air-quality dataset to a compact model, an ESP32 replay, and a browser-based demo.

> **Important:** this repository demonstrates prediction and alert behavior using historical data and pre-recorded test windows. It is not a live indoor air monitor, a certified safety device, or a substitute for an approved air-quality instrument.

## How it works

1. **Read hourly measurements.** The notebook uses the UCI Air Quality dataset included in `1_source_code_and_notebook/data/AirQualityUCI.csv`.
2. **Build examples from past sensor readings.** Each example contains six consecutive hours of seven inputs: five metal-oxide sensor channels (`PT08.S1(CO)`, `PT08.S2(NMHC)`, `PT08.S3(NOx)`, `PT08.S4(NO2)`, `PT08.S5(O3)`) plus temperature (`T`) and relative humidity (`RH`). That is 42 input values per example.
3. **Define the prediction target.** The target is whether the next hour's reference `CO(GT)` value is above 2.5 mg/m³. The reference analyser value is used to create training labels; it is not one of the model inputs.
4. **Train and evaluate a small neural network.** The notebook uses a chronological 70%/15%/15% train/validation/test split so future observations do not leak into training through overlapping time windows. Its MLP has 32 and 16 hidden units and 1,921 parameters.
5. **Convert the model for deployment.** The notebook exports float32 and fully integer-quantized int8 TensorFlow Lite models. It chooses the alert threshold using validation data, prioritizing recall of poor-air hours before precision.
6. **Run an alert policy.** The firmware and browser demo turn a prediction into a `hit` at the chosen threshold. The alert activates after two consecutive hits and clears only when the probability drops 0.10 below the threshold, reducing alert flicker.

## Repository contents

| Path | What it contains |
|---|---|
| `1_source_code_and_notebook/data/` | The hourly UCI dataset used for training and evaluation. |
| `1_source_code_and_notebook/notebook/BreatheEasy.ipynb` | Data preparation, chronological splitting, training, evaluation, quantization, and export pipeline. |
| `1_source_code_and_notebook/models/` | Float32 and int8 TFLite models plus reported metrics. |
| `1_source_code_and_notebook/firmware/BreatheEasy/` | ESP32 Arduino firmware and `model_data.h` with the embedded model and replay test windows. |
| `1_source_code_and_notebook/demo/` | Python script and HTML template for the laptop demo. |
| `2_deployed_model/` | Copies of the model files and metrics for deployment. |
| `3_slides_and_cover/` | Presentation slides, cover sheet, and video script. |
| `1_source_code_and_notebook/README.md` | Additional project and design notes. |

## Get started

Commands below assume you start in the repository root. Create and activate a Python environment, then install the project dependencies:

```powershell
cd 1_source_code_and_notebook
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

On macOS or Linux, activate it with:

```bash
source .venv/bin/activate
```

The dataset is already in the repository. To regenerate the models and firmware data, open `notebook/BreatheEasy.ipynb` in Jupyter and run all cells. For example, from `1_source_code_and_notebook`:

```bash
python -m jupyter notebook notebook/BreatheEasy.ipynb
```

The notebook writes the model and metrics files under `models/` and exports the embedded model/replay data to `firmware/BreatheEasy/model_data.h`. The dataset and project root can be overridden with the `BREATHEEASY_CSV` and `BREATHEEASY_ROOT` environment variables, respectively.

## Run the laptop demo

With the environment activated and current directory set to `1_source_code_and_notebook`:

```bash
python demo/make_demo.py
```

The script runs the int8 model on the same 200 quantized test windows used by the firmware and generates `demo/breatheeasy_demo.html`. Open that file in a browser. The demo replays predictions, shows the ventilation alert, and reports replay accuracy. This is a replay simulation, not live sensor input.

## Run the ESP32 replay

1. Install the **TensorFlowLite_ESP32** library in Arduino IDE.
2. Select **ESP32 Dev Module** and open `1_source_code_and_notebook/firmware/BreatheEasy/BreatheEasy.ino`.
3. Connect an ESP32 board and upload the firmware.
4. Open Serial Monitor at 115200 baud. The firmware runs 200 replay windows, prints each prediction and inference latency, and reports final replay accuracy.

In replay mode, the board uses pre-recorded inputs rather than reading a live gas sensor. GPIO 2 drives the LED and GPIO 4 drives the buzzer when the alert is active.

## Reported results

The checked-in `metrics.json` reports the following test-set results for both model formats:

| Model | Size | Accuracy | F1 | Recall | ROC AUC |
|---|---:|---:|---:|---:|---:|
| Float32 | 9.61 KB | 0.838 | 0.7107 | 0.8433 | 0.9306 |
| Full int8 | 5.59 KB | 0.838 | 0.7107 | 0.8433 | 0.9306 |

The recorded alert threshold is 0.44, and the expected accuracy on the 200-window device replay is 0.83. These are results on this dataset and test split; they do not establish performance in a different environment.

## Limitations

- The dataset represents outdoor urban measurements, not indoor hostel or household air.
- The model uses research-grade sensor channels. Low-cost gas sensors can drift and require calibration; their readings may not match the dataset.
- The ESP32 firmware currently validates inference with replay data. A live sensing loop, sensor calibration, and real-world validation are separate work.
- The alert is a prototype feature, not a medical, emergency, or regulatory warning system.

Dataset source: S. De Vito et al., 2008, UCI Air Quality dataset.
