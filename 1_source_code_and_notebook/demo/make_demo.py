"""BreatheEasy laptop demo (no hardware needed).

Runs the deployed int8 TFLite model on the same 200 replay windows the ESP32 uses,
applies the same alert logic as the firmware, and writes a self-contained HTML page
that plays the result with an on-screen ventilation alert.

Usage (from the project root):
    python demo/make_demo.py
Then open demo/breatheeasy_demo.html in any browser.
"""
import json
import re
from pathlib import Path

import numpy as np
import tensorflow as tf

ROOT = Path(__file__).resolve().parent.parent
HEADER = ROOT / "firmware" / "BreatheEasy" / "model_data.h"
MODEL = ROOT / "models" / "breatheeasy_int8.tflite"
OUT = ROOT / "demo" / "breatheeasy_demo.html"

# Same alert constants as BreatheEasy.ino
ALERT_HITS_REQUIRED = 2
CLEAR_MARGIN = 0.10

header = HEADER.read_text()


def scalar(name, cast):
    m = re.search(rf"const \w+ {name} = (-?[\d.]+)f?;", header)
    return cast(m.group(1))


IN_SCALE = scalar("kInScale", float)
IN_ZP = scalar("kInZeroPoint", int)
OUT_SCALE = scalar("kOutScale", float)
OUT_ZP = scalar("kOutZeroPoint", int)
THRESHOLD = scalar("kAlertThreshold", float)
EXPECTED_ACC = scalar("kExpectedAccuracy", float)

x_block = re.search(r"g_replay_x\[kReplayCount\]\[kInputSize\] = \{(.*?)\n\};", header, re.S).group(1)
replay_x = np.array([[int(v) for v in row.split(",")]
                     for row in re.findall(r"\{([^}]*)\}", x_block)], dtype=np.int8)
y_block = re.search(r"g_replay_y\[kReplayCount\] = \{([^}]*)\};", header).group(1)
replay_y = np.array([int(v) for v in y_block.split(",")], dtype=np.int8)
assert replay_x.shape == (200, 42) and len(replay_y) == 200, "header parse failed"

interp = tf.lite.Interpreter(model_path=str(MODEL))
interp.allocate_tensors()
inp = interp.get_input_details()[0]
out = interp.get_output_details()[0]

probs, hits, alerts = [], [], []
consecutive, alert_on = 0, False
for i in range(len(replay_x)):
    interp.set_tensor(inp["index"], replay_x[i:i + 1])
    interp.invoke()
    raw = int(interp.get_tensor(out["index"])[0, 0])
    prob = (raw - OUT_ZP) * OUT_SCALE
    hit = prob >= THRESHOLD
    consecutive = consecutive + 1 if hit else 0
    if consecutive >= ALERT_HITS_REQUIRED:
        alert_on = True
    elif prob < THRESHOLD - CLEAR_MARGIN:
        alert_on = False
    probs.append(round(float(prob), 4))
    hits.append(int(hit))
    alerts.append(int(alert_on))

correct = sum(int(h == t) for h, t in zip(hits, replay_y))
accuracy = correct / len(replay_y)
print(f"windows: {len(replay_y)} | on-device-equivalent accuracy: {accuracy:.4f} "
      f"(notebook expects {EXPECTED_ACC:.4f})")
print(f"alert windows: {sum(alerts)} | poor-air windows: {int(replay_y.sum())}")

data = {
    "threshold": THRESHOLD,
    "expectedAccuracy": EXPECTED_ACC,
    "windows": [{"label": int(l), "prob": p, "hit": h, "alert": a}
                for l, p, h, a in zip(replay_y, probs, hits, alerts)],
}

template = (Path(__file__).parent / "demo_template.html").read_text()
OUT.write_text(template.replace("__DATA__", json.dumps(data)))
print("wrote", OUT)
