# BreatheEasy

BreatheEasy predicts poor air-quality hours from gas-sensor readings and triggers a ventilation alert. This TinyML project includes the training notebook, TensorFlow Lite models, ESP32 firmware, a browser demo, and presentation materials.

## Project contents

- [`1_source_code_and_notebook/`](1_source_code_and_notebook/) — source code, dataset, notebook, demo, firmware, and model files.
- [`2_deployed_model/`](2_deployed_model/) — deployed TensorFlow Lite models and metrics.
- [`3_slides_and_cover/`](3_slides_and_cover/) — presentation slides, cover sheet, and video script.

For the full project guide, setup instructions, and design notes, see [`1_source_code_and_notebook/README.md`](1_source_code_and_notebook/README.md).

## Run the browser demo

From the project root:

```bash
cd 1_source_code_and_notebook
python -m venv .venv
```

Activate the environment (`.venv\Scripts\activate` on Windows, or `source .venv/bin/activate` on macOS/Linux), then install dependencies and generate/open the demo:

```bash
pip install -r requirements.txt
python demo/make_demo.py
```

Open `demo/breatheeasy_demo.html` in a browser.
