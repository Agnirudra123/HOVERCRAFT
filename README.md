# HoverBot 🛸🌊
### A Smart Vision-Guided Foam Hovercraft for Flood Reconnaissance & Survivor Assistance

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform](https://img.shields.io/badge/Hardware-ESP32--C3%20%7C%20Raspberry%20Pi%203B-blue)](https://www.raspberrypi.com/)
[![WebRTC](https://img.shields.io/badge/Video-WebRTC%20WHEP%20(%3C100ms)-brightgreen)](https://github.com/bluenviron/mediamtx)
[![Edge AI](https://img.shields.io/badge/AI-TensorFlow.js%20COCO--SSD-orange)](https://www.tensorflow.org/js)

**HoverBot** is a low-cost, amphibious Internet of Things (IoT) reconnaissance platform designed to scout flooded and hazardous disaster zones. By riding on a pressurized air cushion with elevated aerial propulsion, HoverBot bypasses the single biggest operational failure mode of rescue boats (underwater propeller entanglement in debris and floating waste) and avoids the heavy gravitational energy drain of aerial drones.

It features a distributed dual-processor architecture, sub-100 ms glass-to-glass WebRTC video streaming, in-browser Edge AI for survivor detection, an outward-facing 1.8" SPI TFT screen for direct survivor communication, and automated Google Drive cloud evidence logging.

---

## 🚀 Key Features

* **Amphibious Air-Cushion Mobility:** Glides seamlessly across water, shallow mud, wet asphalt, and floating debris with zero draft.
* **Distributed Dual-Processor Architecture:**
  * **ESP32-C3 SuperMini:** Deterministic, hard real-time 30 Hz motor PWM and autonomous dual-stage failsafe.
  * **Raspberry Pi 3B:** Hardware H.264 video compression, low-latency WebRTC streaming, and 16 MHz SPI TFT display driver.
* **Sub-100 ms Glass-to-Glass Live Video:** Powered by MediaMTX using WHEP (WebRTC HTTP Egress Protocol) over UDP without third-party cloud servers.
* **Client-Side Edge AI Person Detection:** In-browser TensorFlow.js running COCO-SSD (MobileNetV2 backbone) with local WebGL hardware acceleration.
* **Two-Way Survivor Communication:** Outward-facing 1.8" ST7735 color display allows operators to send real-time reassurance messages (e.g., *"WE SEE YOU"*, *"STAY CALM"*) directly to trapped victims.
* **Automated Cloud Evidence Logging:** Snapshots of detected survivors with bounding boxes and confidence scores are automatically synced to Google Drive with zero manual prompts.
* **Motor Voltage Capping (`capDuty`):** Intelligent firmware compensation for internal L298N BJT voltage drop ($\approx 1.4\text{ V}$), strictly capping 2S Li-ion battery output to $\le 5.0\text{ V}$ to protect coreless motors from burnout.

---

## 🛠️ System Architecture

```text
[ Operator Laptop / Gamepad ]
      │
      ├── (WebSocket Port 81 @ 30 Hz) ───────► [ ESP32-C3 SuperMini ]
      │                                                │
      │                                                ├── 2 kHz PWM ──► [ L298N Driver ] ──► Dual 9020 Motors
      │                                                └── 50 Hz PWM ──► [ 30A ESC ]      ──► 1000 KV BLDC Lift
      │
      ├── (WebRTC WHEP Port 8889 < 100ms) ◄─── [ Raspberry Pi 3B ] ◄── CSI Pi Camera (Hardware H.264)
      │
      ├── (WebSocket Port 8765) ──────────────► [ Raspberry Pi 3B ] ──► 1.8" ST7735 SPI TFT Display
      │
      └── (Local HTTP Port 5050) ─────────────► [ Local Saver Daemon ] ──► Auto-Sync to Google Drive
