# Automotive Edge-AI Copilot

**Privacy-First Adaptive Driver Safety & Comfort System**  
ESP32-DevKit-V1  |  Wokwi Simulation  |  FreeRTOS  |  TinyML

## Table of Contents
1. [Project Overview](#project-overview)
2. [Features](#features)
3. [Hardware Components & Wiring](#hardware-components--wiring)
4. [Software Architecture](#software-architecture)
5. [Getting Started](#getting-started)
6. [Usage & Validation](#usage--validation)
7. [Web Dashboard](#web-dashboard)
8. [Customization & Extension](#customization--extension)
9. [Troubleshooting](#troubleshooting)
10. [License](#license)

## Project Overview
The **Automotive Edge-AI Copilot** is a standalone embedded device that continuously fuses driver physiological proxies, micro-gestures, and cabin-environment data—entirely on-device—to deliver personalized safety and comfort interventions with full explainability and zero raw-data export.

## Features
* **Multimodal Sensing** — IMU, HRV proxy, CO₂, temperature, humidity, ambient light, noise  
* **Edge-Only AI** — Quantized 1-D CNN (500 ms cycle) + on-device Q-learning  
* **Explainable Interventions** — Plain-language OLED messages, LED/buzzer alerts  
* **Privacy-First Design** — No cloud, GDPR-compliant  
* **Professional Web Dashboard** — Real-time metrics via built-in Wi-Fi AP

## Hardware Components & Wiring
| Component | Wokwi Type | ESP32 Pin | VCC | GND |
|-----------|-----------|-----------|-----|-----|
| SSD1306 OLED | board-ssd1306 | SDA→21, SCL→22 | 3V3 | GND |
| MPU6050 IMU | wokwi-mpu6050 | SDA→21, SCL→22 | 3V3 | GND |
| DHT22 | wokwi-dht22 | DATA→4 | 3V3 | GND |
| CO₂ Pot | wokwi-analog-pot | SIG→32 (A4) | 3V3 | GND |
| HRV Pot | wokwi-analog-pot | SIG→33 (A5) | 3V3 | GND |
| Lux Pot | wokwi-analog-pot | SIG→34 (A6) | 3V3 | GND |
| Noise Pot | wokwi-analog-pot | SIG→35 (A7) | 3V3 | GND |
| Vent Servo | wokwi-servo | SIG→18 | 3V3 | GND |
| Buzzer | wokwi-buzzer | SIG→19 | — | GND |
| Risk LED | wokwi-led (red) | Anode→23 | — | Cathode→GND |
| Status LED | wokwi-led (green) | Anode→25 | — | Cathode→GND |
| Push-Button | wokwi-pushbutton | One leg→0 | — | Other leg→GND |

## Software Architecture
* **FreeRTOS Tasks** — Sensors (100 Hz), AI (500 ms), Control, Web Server  
* **Edge AI Engine** — 12-feature vector ➜ 8-hidden-node network ➜ risk & comfort  
* **Reinforcement Learning** — Q-learning (8 states × 4 actions)  
* **Explainability** — Rule-based natural-language explanations on OLED

## Getting Started
1. Clone this repo.  
2. Open folder in **VS Code**.  
3. Install **Wokwi Simulator** extension.  
4. Ensure files: `diagram.json`, `sketch.ino`, `wokwi.toml`.  
5. Add libs via Wokwi panel: Adafruit GFX, SSD1306, MPU6050, DHT, ESP32Servo, ArduinoJson.  
6. Press **Simulate**.  
7. OLED shows **SYSTEM READY** and AP IP; open in browser.

## Usage & Validation
* Twist pots to vary CO₂, HRV, Lux, Noise.  
* Shake IMU to simulate driver restlessness.  
* Observe servo angle, LEDs, buzzer, OLED messages.  
* Dashboard: connect to **Copilot-AP / 12345678** → `http://192.168.4.1`.

## Web Dashboard
Real-time JSON endpoint at `/api/status` feeds a responsive HTML dashboard showing Risk, Comfort, Confidence, AI explanation, and sensor readings.

## Customization & Extension
* Replace placeholder AI weights with Edge-Impulse-trained TFLM model.  
* Add real sensors via I²C or CAN bus.  
* Implement ISO 26262 safety monitors.  
* Extend RL policy for energy optimization.

## Troubleshooting
| Issue | Fix |
|-------|-----|
| Unpowered parts in Wokwi | Check 3V3/GND wiring |
| VS Code IntelliSense missing headers | Use Arduino extension or configure `c_cpp_properties.json` |
| Build-server busy online | Run simulation locally with Wokwi VS Code extension |

