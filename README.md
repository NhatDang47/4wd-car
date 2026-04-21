<div align="right">
  <a href="README.md"><img alt="Tiếng Việt" src="https://img.shields.io/badge/Tiếng%20Việt-VN-red?style=for-the-badge"></a>
  <a href="README_en.md"><img alt="English" src="https://img.shields.io/badge/English-EN-blue?style=for-the-badge"></a>
</div>

# ESP32 4WD Rover - High-Performance WebSocket Control

Bản phân phối mã nguồn điều khiển xe 4 bánh chủ động (4WD) sử dụng **ESP-IDF Framework** trên môi trường **PlatformIO**. Dự án tập trung vào việc tối ưu hóa hiệu suất truyền động và giảm thiểu độ trễ giao tiếp thời gian thực thông qua giao thức **WebSocket**.

## 🚀 Tính Năng Chính (Key Features)

* **Điều Khiển Thời Gian Thực (Real-time Control):** Sử dụng kết nối WebSocket (thay vì HTTP) để đạt tốc độ phản hồi tức thì và giảm tối đa độ trễ.
* **PWM Ramping Logic:** Tích hợp cơ chế tăng tốc mượt mà để vượt qua ma sát tĩnh ban đầu, đồng thời bảo vệ phần cứng khỏi dòng khởi động quá cao (Peak Current Protection).
* **Power Saving Mode:** Tự động điều chỉnh giảm PWM xuống mức duy trì (Save Mode) sau khi xe đã đạt quán tính nhằm kéo dài thời lượng pin.
* **Safety Failsafe:** Tính năng tự động phanh (Short Brake) kích hoạt ngay lập tức nếu mất kết nối mạng hoặc không nhận được tín hiệu (Heartbeat timeout > 600ms).
* **Smart WiFi & AP Fallback:** Tự động lưu thông tin WiFi vào Flash (NVS). Tự động phát WiFi (AP Mode) với tên `4wd-car` nếu mất kết nối, cho phép cấu hình mạng mới hoặc ngắt kết nối trực tiếp trên giao diện Web.
* **Kiến Trúc Module (Modular Architecture):** Mã nguồn được phân chia rõ ràng giữa tầng tương tác phần cứng (Hardware Driver), quản lý kết nối mạng (Network Manager) và logic ứng dụng (Application Logic).

---

## 🛠 Kiến Trúc Phần Cứng (Hardware Architecture)

### Linh kiện sử dụng
* **Vi điều khiển (MCU):** ESP32 Dev Kit V1
* **Mạch công suất (Motor Driver):** 2x L298N Dual H-Bridge
* **Cơ cấu chấp hành:** 4x Động cơ DC giảm tốc
* **Hệ điều hành:** FreeRTOS (Chạy đa nhân - Dual-core execution)

### Sơ Đồ Chân (Pin Mapping)
| Động cơ (Motor) | Chức năng | Chân ESP32 | LEDC Channel | Phía (Side) |
| :--- | :--- | :--- | :--- | :--- |
| **Trước Phải (FR)** | IN1 / IN2 / ENA | 23 / 21 / 22 | LEDC_CH0 | Phải |
| **Sau Phải (RR)** | IN3 / IN4 / ENB | 18 / 19 / 17 | LEDC_CH1 | Phải |
| **Trước Trái (FL)** | IN1 / IN2 / ENA | 33 / 14 / 13 | LEDC_CH2 | Trái |
| **Sau Trái (RL)** | IN3 / IN4 / ENB | 25 / 26 / 27 | LEDC_CH3 | Trái |

---

## 🏗 Cấu Trúc Phần Mềm (Software Stack)

### Cấu trúc Thư mục (Project Structure)
```text
.
├── lib/
│   ├── MotorDrive/      # Driver điều khiển LEDC PWM & Kinematics
│   ├── WiFiManager/     # Xử lý kết nối WiFi (STA & AP Fallback) & NVS Storage
│   └── WebController/   # Server WebSocket & Giao diện Web UI (HTML/JS)
├── src/
│   └── main.c           # Entry point của ứng dụng & State Machine
├── sdkconfig.defaults   # Cấu hình hệ thống ESP-IDF (Đã bật WebSocket)
└── platformio.ini       # Cấu hình môi trường build PlatformIO
```

### State Machine Điều Khiển (Control Logic)
Hệ thống vận hành dựa trên 4 trạng thái PWM để tối ưu hoá di chuyển:
1.  **IDLE:** Dừng hoàn toàn.
2.  **RAMP_UP:** Tăng nhanh giá trị PWM để thắng ma sát tĩnh.
3.  **PEAK:** Giữ mức PWM tối đa (Peak) trong thời gian ngắn (450ms) để bắt đầu chuyển động hoặc xoay tại chỗ.
4.  **SAVE:** Giảm PWM về mức ổn định (70% - 80%) để duy trì tốc độ, tối ưu hóa năng lượng và bảo vệ quá nhiệt cho L298N.

---

## 💻 Cài Đặt & Build (Installation & Build)

### Yêu Cầu Hệ Thống (Prerequisites)
* Hệ điều hành Linux, Windows hoặc macOS.
* PlatformIO Core hoặc PlatformIO IDE (VS Code Extension).
* Framework ESP-IDF (được quản lý tự động qua PlatformIO).

### Các Bước Build & Nạp Code
1. **Clone repository về máy:**
```bash
git clone https://github.com/NhatDang47/4wd-car.git
cd 4wd-car
```

2. **Cấu hình WiFi qua giao diện Web:** 
Trong lần chạy đầu tiên, mạch chưa có thông tin WiFi nên sẽ tự động phát mạng tên `4wd-car` (không mật khẩu). Bạn dùng điện thoại kết nối vào, truy cập IP `192.168.4.1` để nhập WiFi nhà bạn. Hệ thống sẽ lưu lại và tự động kết nối cho các lần sau. Lệnh khởi tạo mạng nằm trong `src/main.c`:
```c
// Khởi tạo WiFi (Đọc NVS hoặc chuyển sang AP Mode)
wifi_manager_init(); 
```

3. **Cấu hình Menuconfig (tuỳ chọn):**
File `sdkconfig.defaults` đã được thiết lập sẵn các flag (ví dụ: bật `CONFIG_HTTPD_WS_SUPPORT=y`). Tuy nhiên, bạn có thể thay đổi thêm cấu hình bằng lệnh:
```bash
pio run -t menuconfig
```

4. **Biên dịch và Nạp chương trình:**
Kết nối mạch ESP32 và chạy lệnh:
```bash
pio run -t upload
```

---

## 🎮 Hướng Dẫn Sử Dụng (Usage)
1. Sau khi nạp code thành công, mở **Serial Monitor** (baud rate 115200) để lấy **Địa chỉ IP** do ESP32 phát ra.
2. Dùng điện thoại hoặc máy tính kết nối **cùng một mạng WiFi**. Mở trình duyệt (Chrome/Safari) và truy cập vào địa chỉ IP đó.
3. Tại giao diện điều khiển, bạn có thể:
   * Chạm vào các nút điều hướng trên màn hình.
   * Hoặc sử dụng các phím **W, A, S, D** trên bàn phím máy tính để điều khiển xe.

> **⚠️ Cảnh Báo Quan Trọng (Warning):** Luôn sử dụng nguồn pin rời (như pin 2S/3S Li-ion hoặc LiPo) có dòng xả cao để cấp nguồn cho động cơ. **TUYỆT ĐỐI KHÔNG** lấy nguồn cấp cho Motor Driver từ chân nguồn 5V/VIN trên board ESP32 khi đang cắm cáp USB vào máy tính. Điều này có thể gây sụt áp làm reset ESP32 hoặc cháy hỏng mạch.

---

## 📜 Giấy Phép (License)
Dự án được phân phối theo các điều khoản của [MIT License](LICENSE).
