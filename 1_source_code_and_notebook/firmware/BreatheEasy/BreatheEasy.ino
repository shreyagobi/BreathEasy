// BreatheEasy: ESP32 inference firmware (TensorFlow Lite Micro, full-int8 model).
//
// Mode: REPLAY. The board runs the int8 model on 200 pre-quantised test windows
// from model_data.h, one window every kReplayPeriodMs. This is the approved
// simulation path. Live sensing is a separate step that needs the sensor hardware.
//
// Library: "TensorFlowLite_ESP32" (Arduino Library Manager), classic MicroInterpreter API.
// Board: ESP32 Dev Module (ESP-WROOM-32). Serial monitor: 115200 baud.

#include <string.h>
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/version.h"
#include "model_data.h"

constexpr int kLedPin = 2;
constexpr int kBuzzerPin = 4;
constexpr unsigned long kReplayPeriodMs = 1000;  // 1 s per window in replay mode
constexpr int kAlertHitsRequired = 2;            // consecutive hits before the alert fires
constexpr float kClearMargin = 0.10f;            // hysteresis: clear only this far below threshold
constexpr int kArenaSize = 16 * 1024;            // tensor arena in SRAM

namespace {
tflite::MicroErrorReporter micro_error_reporter;
tflite::ErrorReporter* error_reporter = &micro_error_reporter;
const tflite::Model* model = nullptr;
tflite::MicroMutableOpResolver<2> resolver;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;
alignas(16) uint8_t tensor_arena[kArenaSize];

int replay_index = 0;
int consecutive_hits = 0;
bool alert_active = false;
int correct = 0;
}  // namespace

[[noreturn]] void halt(const char* reason) {
  Serial.println(reason);
  while (true) {
    delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(kLedPin, OUTPUT);
  pinMode(kBuzzerPin, OUTPUT);
  digitalWrite(kLedPin, LOW);
  digitalWrite(kBuzzerPin, LOW);

  model = tflite::GetModel(g_model);
  if (model->version() != TFLITE_SCHEMA_VERSION) {
    halt("model schema version mismatch");
  }

  resolver.AddFullyConnected();
  resolver.AddLogistic();

  static tflite::MicroInterpreter static_interpreter(model, resolver, tensor_arena, kArenaSize,
                                                     error_reporter);
  interpreter = &static_interpreter;
  if (interpreter->AllocateTensors() != kTfLiteOk) {
    halt("AllocateTensors failed: increase kArenaSize");
  }

  input = interpreter->input(0);
  output = interpreter->output(0);
  if (input->type != kTfLiteInt8 || output->type != kTfLiteInt8) {
    halt("model is not full int8");
  }
  if (input->dims->data[input->dims->size - 1] != kInputSize) {
    halt("input size does not match kInputSize");
  }

  Serial.println("BreatheEasy replay: int8 model loaded");
  Serial.print("tensor arena used (bytes): ");
  Serial.print(interpreter->arena_used_bytes());
  Serial.print(" of ");
  Serial.println(kArenaSize);
  Serial.print("alert threshold: ");
  Serial.println(kAlertThreshold, 2);
  Serial.println("idx,label,prob,hit,alert,latency_us");
}

void loop() {
  if (replay_index >= kReplayCount) {
    Serial.print("replay done. on-device accuracy = ");
    Serial.print(static_cast<float>(correct) / kReplayCount, 4);
    Serial.print(" (notebook expects ");
    Serial.print(kExpectedAccuracy, 4);
    Serial.println(")");
    while (true) {
      delay(1000);
    }
  }

  memcpy(input->data.int8, g_replay_x[replay_index], kInputSize);

  unsigned long start_us = micros();
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Invoke failed");
    replay_index++;
    delay(kReplayPeriodMs);
    return;
  }
  unsigned long latency_us = micros() - start_us;

  float prob = (static_cast<float>(output->data.int8[0]) - kOutZeroPoint) * kOutScale;
  bool hit = prob >= kAlertThreshold;

  consecutive_hits = hit ? consecutive_hits + 1 : 0;
  if (consecutive_hits >= kAlertHitsRequired) {
    alert_active = true;
  } else if (prob < kAlertThreshold - kClearMargin) {
    alert_active = false;
  }
  digitalWrite(kLedPin, alert_active ? HIGH : LOW);
  digitalWrite(kBuzzerPin, alert_active ? HIGH : LOW);

  if ((hit ? 1 : 0) == g_replay_y[replay_index]) {
    correct++;
  }

  Serial.print(replay_index);
  Serial.print(',');
  Serial.print(g_replay_y[replay_index]);
  Serial.print(',');
  Serial.print(prob, 4);
  Serial.print(',');
  Serial.print(hit ? 1 : 0);
  Serial.print(',');
  Serial.print(alert_active ? 1 : 0);
  Serial.print(',');
  Serial.println(latency_us);

  replay_index++;
  delay(kReplayPeriodMs);
}
