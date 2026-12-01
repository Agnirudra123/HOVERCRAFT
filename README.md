# HoverBot 🛸🌊
### A Smart Vision-Guided Foam Hovercraft for Flood Reconnaissance & Survivor Assistance

[![Platform](https://img.shields.io/badge/Hardware-ESP32--C3%20%7C%20Raspberry%20Pi%203B-blue)](https://www.raspberrypi.com/)
[![WebRTC](https://img.shields.io/badge/Video-WebRTC%20WHEP%20(%3C100ms)-brightgreen)](https://github.com/bluenviron/mediamtx)
[![Edge AI](https://img.shields.io/badge/AI-TensorFlow.js%20COCO--SSD-orange)](https://www.tensorflow.org/js)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)

**HoverBot** is a low-cost, amphibious Internet of Things (IoT) reconnaissance platform designed to scout flooded and hazardous disaster zones. By riding on a pressurized air cushion with elevated aerial propulsion, HoverBot bypasses the single biggest operational failure mode of rescue boats (underwater propeller entanglement in debris, plastic waste, and vegetation) and avoids the heavy gravitational energy drain of aerial drones.

It features a distributed dual-processor architecture, sub-100 ms glass-to-glass WebRTC video streaming, in-browser Edge AI for survivor detection, an outward-facing 1.8" SPI TFT screen for direct survivor communication, and automated Google Drive cloud evidence logging.

---

## 📸 Prototype Gallery

| Hardware Top View | Hardware Side Profile |
| :---: | :---: |
| ![HoverBot Top View](assets/hoverbot_top.jpg) | ![HoverBot Side View](assets/hoverbot_side.jpg) |

| Ground Station HUD & Edge AI | Interactive 1.8" TFT Display |
| :---: | :---: |
| ![Operator HUD](assets/hud_dashboard.png) | ![TFT Screen](assets/tft_screen.jpg) |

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
```

---

## 🔌 Hardware Specifications & Pinout

| Component | Purpose | Interface / Protocol |
| :--- | :--- | :--- |
| **ESP32-C3 SuperMini** | Motor Control & Failsafe | 2.4 GHz Wi-Fi / Hardware Timers |
| **Raspberry Pi 3B** | Video Server & Display Host | CSI Camera Interface / SPI0 Bus |
| **1000 KV Outrunner BLDC** | Air Cushion Lift Generation | 30A ESC (50 Hz, $1000\text{–}2000\ \mu\text{s}$) |
| **Dual 9020 Coreless Motors**| Thrust & Differential Steering| L298N Dual H-Bridge (2 kHz PWM) |
| **1.8" ST7735 Color TFT** | Survivor Messaging & Telemetry | SPI0 Bus (16 MHz) |
| **Raspberry Pi Camera Module**| Live Reconnaissance Capture | CSI-2 Bus |

### 1.8" SPI TFT to Raspberry Pi 3B Wiring:
* **VCC:** Physical Pin 1 (3.3V)
* **GND:** Physical Pin 6 (GND)
* **CS:** Physical Pin 24 (GPIO 8 / SPI0 CE0)
* **RESET:** Physical Pin 22 (GPIO 25)
* **A0 / DC:** Physical Pin 18 (GPIO 24)
* **SDA / MOSI:** Physical Pin 19 (GPIO 10 / SPI0 MOSI)
* **SCK / SCL:** Physical Pin 23 (GPIO 11 / SPI0 SCLK)
* **LED / BL:** Physical Pin 17 (3.3V)

---

## 💻 Tech Stack & Software

* **Embedded Firmware:** C++ / Arduino Core, ESP-IDF Wi-Fi Stack, WebSocketsServer
* **SBC (Raspberry Pi):** Python 3, `lgpio`, `spidev`, Pillow, MediaMTX (WHEP WebRTC)
* **Ground Station HUD:** HTML5, CSS3 (High-Contrast Monochrome HUD), Modern JavaScript (ES6)
* **Machine Learning:** TensorFlow.js, COCO-SSD (`lite_mobilenet_v2`)
* **Cloud Sync:** Python Threading HTTP Server, Google Drive for Desktop Daemon

---

## 📊 Measured Benchmark Results

| Parameter | Measured Value | Operational Significance |
| :--- | :---: | :--- |
| **Control Latency (ESP32 RTT)** | **$12\text{–}28\text{ ms}$** | Real-time, instant gamepad responsiveness |
| **Video Latency (MediaMTX WebRTC)**| **$< 95\text{ ms}$** | Glass-to-glass, zero noticeable piloting lag |
| **Edge AI Inference Speed** | **$6.5\text{–}7.0\text{ FPS}$** | Smooth real-time survivor tracking |
| **Failsafe Response Time** | **$3.0\text{ s} \pm 0.05\text{ s}$** | Immediate water-landing protection |
| **Propulsion Voltage Limit** | **$\le 4.95\text{ V}$** | Safe thermal operation from 8.0V battery |
| **Wi-Fi Signal Strength (2.4 GHz)**| **$-38\text{ to }-52\text{ dBm}$**| Stable link on dedicated Channel 1 |
| **TFT Message Display Latency** | **$< 150\text{ ms}$** | Near-instantaneous visual reassurance |

---

## 👥 Authors & Team

Developed as an Internet of Things (CS2404) Capstone project at **RV University, Bengaluru**:
* **Agnirudra Das**
* **Ankush N Gowda**
* **Amoghavarsh S**
* **Abhijeet**

*Guided by:* **Dr. Ramachandran V**, School of Computer Science & Engineering.

---

## 📜 License
This project is open-source under the [MIT License](LICENSE).
