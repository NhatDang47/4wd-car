<div align="right">
  <a href="README.md"><img alt="Tiếng Việt" src="https://img.shields.io/badge/Tiếng%20Việt-VN-red?style=for-the-badge"></a>
  <a href="README_en.md"><img alt="English" src="https://img.shields.io/badge/English-EN-blue?style=for-the-badge"></a>
</div>

# ESP32 4WD Rover - High-Performance WebSocket Control

Source code distribution for controlling an active 4-wheel drive (4WD) rover using the **ESP-IDF Framework** in the **PlatformIO** environment. The project focuses on optimizing drive performance and minimizing real-time communication latency via the **WebSocket** protocol.

## 🚀 Key Features

* **Real-time Control:** Uses WebSocket connection (instead of HTTP) to achieve instantaneous response and minimize latency.
* **PWM Ramping Logic:** Integrates a smooth acceleration mechanism to overcome initial static friction while protecting hardware from high peak startup currents (Peak Current Protection).
* **Power Saving Mode:** Automatically drops PWM down to a maintenance level (Save Mode) after the vehicle has gained momentum to extend battery life.
* **Safety Failsafe:** Automatic braking (Short Brake) activates immediately if network connection is lost or no signal is received (Heartbeat timeout > 600ms).
* **Smart WiFi & AP Fallback:** Automatically saves WiFi credentials to Flash memory (NVS). Broadcasts its own WiFi network (AP Mode) named `4wd-car` if the connection fails, featuring a Web UI to configure a new network or disconnect directly from the browser.
* **Modular Architecture:** Clear separation between Hardware Driver, Network Manager, and Application Logic.

---

## 🛠 Hardware Architecture

### Components 
* **MCU:** ESP32 Dev Kit V1
* **Motor Driver:** 2x L298N Dual H-Bridge
* **Actuators:** 4x DC Gear Motors
* **OS:** FreeRTOS (Dual-core execution)

### Pin Mapping
| Motor | Function | ESP32 Pin | LEDC Channel | Side |
| :--- | :--- | :--- | :--- | :--- |
| **Front Right (FR)** | IN1 / IN2 / ENA | 23 / 21 / 22 | LEDC_CH0 | Right |
| **Rear Right (RR)** | IN3 / IN4 / ENB | 18 / 19 / 17 | LEDC_CH1 | Right |
| **Front Left (FL)** | IN1 / IN2 / ENA | 33 / 14 / 13 | LEDC_CH2 | Left |
| **Rear Left (RL)** | IN3 / IN4 / ENB | 25 / 26 / 27 | LEDC_CH3 | Left |

---

## 🏗 Software Stack

### Project Structure
```text
.
├── lib/
│   ├── MotorDrive/      # LEDC PWM & Kinematics Driver
│   ├── WiFiManager/     # WiFi Connection Handler (STA & AP Fallback) & NVS Storage
│   └── WebController/   # WebSocket Server & Web UI (HTML/JS)
├── src/
│   └── main.c           # Application Entry point & State Machine
├── sdkconfig.defaults   # ESP-IDF System Config (WebSocket enabled)
└── platformio.ini       # PlatformIO Build Config
```

### Control Logic State Machine
The system operates based on 4 PWM states to optimize movement:
1.  **IDLE:** Complete stop.
2.  **RAMP_UP:** Rapidly increase PWM value to overcome static friction.
3.  **PEAK:** Maintain maximum PWM level (Peak) for a short duration (450ms) to start moving or turning in place.
4.  **SAVE:** Reduce PWM to a stable level (70% - 80%) to maintain speed, optimize energy, and prevent L298N overheating.

---

## 💻 Installation & Build

### Prerequisites
* Linux, Windows or macOS operating system.
* PlatformIO Core or PlatformIO IDE (VS Code Extension).
* ESP-IDF Framework (managed automatically via PlatformIO).

### Build & Upload Steps
1. **Clone repository:**
```bash
git clone https://github.com/NhatDang47/4wd-car.git
cd 4wd-car
```

2. **Configure WiFi via Web UI:** 
On the first boot, the ESP32 has no saved network and will automatically broadcast a WiFi network named `4wd-car` (no password). Connect to this network, go to IP `192.168.4.1` on your browser, and enter your home WiFi credentials. The system will save them for future use. The network initialization in `src/main.c` is:
```c
// Init WiFi (Load from NVS or Fallback to AP Mode)
wifi_manager_init(); 
```

3. **Menuconfig (optional):**
The `sdkconfig.defaults` file comes pre-configured (e.g., `CONFIG_HTTPD_WS_SUPPORT=y` is enabled). However, you can change additional configurations using the command:
```bash
pio run -t menuconfig
```

4. **Build and Upload:**
Connect the ESP32 board and run:
```bash
pio run -t upload
```

---

## 🎮 Usage
1. After successful code upload, open the **Serial Monitor** (baud rate 115200) to get the **IP Address** assigned to the ESP32.
2. Use a smartphone or computer connected to the **same WiFi network**. Open a web browser (Chrome/Safari) and go to that IP address.
3. On the control interface, you can:
   * Touch the navigation buttons on the screen.
   * Or use the **W, A, S, D** keys on your computer keyboard to steer the car.

> **⚠️ Important Warning:** Always use an external battery (like a high-discharge 2S/3S Li-ion or LiPo) to power the motors. **NEVER** power the Motor Driver from the 5V/VIN pin on the ESP32 board while the USB cable is plugged into the computer. This can cause voltage drops that reset the ESP32 or damage your USB port/board.

---

## 📜 License
This project is distributed under the terms of the [MIT License](LICENSE).
