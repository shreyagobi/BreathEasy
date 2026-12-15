# BreatheEasy: 3-minute project video script

Record this yourself. The video must show your own working system. The brief requires the video to be exactly 3 minutes, so time each section while you practise.

Before recording, state at the start (in the video and at the live demo) that deployment is shown through a simulation or replay, if no ESP32 is used.

| Time | Scene (what is on screen) | What you say |
|---|---|---|
| 0:00 to 0:20 | Title slide, then the problem: a stuffy hostel room, nobody notices | "Hostel air can turn poor without anyone noticing. Residents and wardens need an early warning, and it should work without sending data to the cloud." |
| 0:20 to 0:50 | Slide 2: the 5-stage workflow | "Sensors feed six hours of readings into a small model, which predicts poor air in the next hour. The alert runs on-device." |
| 0:50 to 1:30 | Slide 3 and the notebook: architecture, model sizes | "The model has 1,921 parameters. I converted it to int8, which is 5.6 KB and keeps the same accuracy as float32." |
| 1:30 to 1:50 | Slide 4: confusion matrix | "On the test period it catches 84% of poor-air hours. The costliest error is a missed hour, so I set the threshold to keep recall at 90% on validation." |
| 1:50 to 2:40 | Screen recording: the replay page (`demo/breatheeasy_demo.html`) or the ESP32 serial output with the LED/buzzer | Show the VENTILATE NOW banner firing and clearing. Narrate what triggers it: two consecutive hits above 0.44. |
| 2:40 to 3:00 | Slide 5: limits and next steps | "The data is outdoor air, so this is a proxy. The next step is recording indoor readings with a real sensor and retraining." |

Tips
- Practise until each section fits its time. The evaluation gives you 3 minutes for the video, so do not run over.
- Record the screen at 1080p. Keep the cursor visible when you point at the alert.
- Keep the live demo and the presentation to 5 minutes, and be ready for the 2-minute viva.
