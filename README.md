# Hệ Thống Cảnh Báo Rò Rỉ Nước IoT# 💧 Water Leak Monitor PRO v2.0



## Mô tả dự án<div align="center">

Ứng dụng IoT xây dựng hệ thống cảnh báo rò rỉ nước trên ESP32 với Web Dashboard.

![Version](https://img.shields.io/badge/version-2.0-blue.svg)

### Tính năng chính:![ESP32](https://img.shields.io/badge/ESP32-Supported-green.svg)

- ✅ Phát hiện rò rỉ trực tiếp qua 4 zone cảm biến![MQTT](https://img.shields.io/badge/MQTT-Enabled-orange.svg)

- ✅ Phát hiện rò rỉ ẩn dựa trên lưu lượng nước

- ✅ Điều khiển van nước tự động/thủ công**Hệ thống giám sát rò rỉ nước IoT thông minh với ESP32**

- ✅ Cảnh báo đa kênh (LED, buzzer, web notification)

- ✅ Web Dashboard theo dõi real-time**Tác giả: Trần Tấn Tài**

- ✅ Lưu trữ cấu hình và lịch sử

**Môn học: IoT**

### Công nghệ sử dụng:

- **Hardware:** ESP32, Water Sensors, Flow Meter, Relay Module[Tính năng](#-tính-năng) •

- **Protocol:** MQTT, WiFi[Cài đặt](#-cài-đặt) •

- **Frontend:** HTML5/CSS3, JavaScript, Chart.js[Sử dụng](#-hướng-dẫn-sử-dụng) •

- **Development:** Arduino IDE, Wokwi Simulator[API](#-mqtt-api)



## Cấu trúc project</div>

```

├── sketch.ino          # Firmware ESP32---

├── index.html          # Web Dashboard

├── app.js              # JavaScript logic## 📖 Giới thiệu

├── diagram.json        # Wokwi simulation

├── libraries.txt       # Danh sách thư viện**Water Leak Monitor PRO** là hệ thống IoT hoàn chỉnh để phát hiện và cảnh báo rò rỉ nước trong gia đình/văn phòng. Hệ thống sử dụng ESP32 kết hợp với dashboard web real-time, cho phép giám sát và điều khiển từ xa qua MQTT.

└── README.md           # Tài liệu dự án

```### 🎯 Ứng dụng thực tế

- Phát hiện rò rỉ tại bồn rửa, máy giặt, bình nước nóng

## Hướng dẫn sử dụng- Giám sát đường ống nước trong tường (phát hiện rò rỉ ẩn)

- Tự động ngắt van nước khi phát hiện sự cố

### 1. Chạy trên Wokwi Simulator- Cảnh báo qua web/mobile/email

1. Truy cập [Wokwi.com](https://wokwi.com)

2. Upload các file `sketch.ino` và `diagram.json`---

3. Chạy simulation

## ✨ Tính năng

### 2. Triển khai thực tế

1. Nạp code `sketch.ino` vào ESP32### 🔧 Phần cứng (ESP32)

2. Kết nối phần cứng theo sơ đồ| Tính năng | Mô tả |

3. Mở `index.html` để sử dụng Web Dashboard|-----------|-------|

| 📍 **4 Zone giám sát** | Phát hiện nước tại 4 vị trí độc lập |

### 3. Cấu hình| 🔍 **Phát hiện rò rỉ ẩn** | Phân tích flow meter phát hiện rò rỉ trong tường |

- Cập nhật WiFi credentials trong code ESP32| ⚡ **Tự động ngắt van** | Relay điều khiển van điện từ |

- Thay đổi MQTT broker nếu cần| 🔊 **Cảnh báo âm thanh** | Buzzer báo động khi có sự cố |

- Điều chỉnh ngưỡng phát hiện rò rỉ| 💡 **LED trạng thái** | 3 LED: Bình thường (xanh), Trực tiếp (đỏ), Ẩn (vàng) |

| 📡 **WiFi + MQTT** | Truyền dữ liệu real-time, điều khiển từ xa |

## Demo| 💾 **Lưu cấu hình** | NVS Flash lưu giữ settings sau khi tắt nguồn |

- **Wokwi Project:** [Link demo](https://wokwi.com)| 📊 **Thống kê** | Đếm số lần rò rỉ, uptime, WiFi reconnects |

- **Video:** [Link video demo]

### 🌐 Dashboard Web

## Thông tin sinh viên| Tính năng | Mô tả |

- **Họ tên:** Trần Tấn Tài|-----------|-------|

- **MSSV:** 2001224207| 📱 **Responsive** | Tương thích mobile, tablet, desktop |

- **Trường:** ĐH Công Thương TP.HCM| 🌙 **Dark/Light mode** | Giao diện sáng/tối tuỳ chọn |

- **Môn:** Internet of Things| 📈 **Biểu đồ real-time** | Chart.js hiển thị flow % theo thời gian |

- **GVHD:** Ths. Võ Hoàng Hải| 🎛️ **Bảng điều khiển** | Điều khiển van, reset, test thiết bị |

| ⚙️ **Cài đặt từ xa** | Thay đổi ngưỡng, timeout qua web |

## License| 🔔 **Thông báo** | Browser notifications, sound alerts |

MIT License - Xem file LICENSE để biết thêm chi tiết.| 📥 **Export dữ liệu** | Xuất JSON/CSV để phân tích |
| 📜 **Lịch sử & Events** | Log đầy đủ các sự kiện |

---

## 🛠 Cài đặt

### Yêu cầu
- **Hardware**: ESP32 DevKit (hoặc tương đương)
- **Software**: Arduino IDE 2.x hoặc PlatformIO
- **Browser**: Chrome, Firefox, Edge (để mở dashboard)

### 1️⃣ Cài đặt Libraries

```
# Arduino IDE: Tools > Manage Libraries > Install:
- WiFi (built-in)
- PubSubClient
- ArduinoJson
- Preferences (built-in)
```

### 2️⃣ Upload Code ESP32

1. Mở `sketch.ino` trong Arduino IDE
2. Chọn Board: **ESP32 Dev Module**
3. Cấu hình WiFi trong code:
   ```cpp
   const char* WIFI_SSID = "Your-WiFi-Name";
   const char* WIFI_PASS = "Your-WiFi-Password";
   ```
4. Click **Upload**

### 3️⃣ Mở Dashboard Web

**Option A: Local file**
- Mở `index.html` bằng trình duyệt

**Option B: Local server**
```bash
# Python 3
python -m http.server 8000

# Node.js
npx serve .

# Sau đó mở http://localhost:8000
```

**Option C: Wokwi Simulator**
- Truy cập https://wokwi.com
- Import `diagram.json` và `sketch.ino`
- Click Run

---

## 🔌 Sơ đồ kết nối

```
ESP32 DevKit          Components
─────────────         ──────────────
GPIO32 ──────────────► Zone 1 Sensor (Water sensor / Float switch)
GPIO33 ──────────────► Zone 2 Sensor
GPIO25 ──────────────► Zone 3 Sensor
GPIO26 ──────────────► Zone 4 Sensor
GPIO34 ──────────────► Flow Meter (Analog signal)
GPIO16 ──────────────► Relay Module (Valve control)
GPIO17 ──────────────► Buzzer
GPIO2  ──────────────► LED Green (Normal)
GPIO4  ──────────────► LED Red (Direct leak)
GPIO5  ──────────────► LED Yellow (Hidden leak)
3.3V   ──────────────► Sensors VCC
5V     ──────────────► Relay VCC
GND    ──────────────► Common GND
```

### Sensors hoạt động:
- **Water sensors**: Khi có nước → Output LOW (active low)
- **Flow meter**: ADC 0-4095, >22% = có nước chảy

---

## 📖 Hướng dẫn sử dụng

### Logic phát hiện rò rỉ

#### 🔴 Rò rỉ trực tiếp (Direct Leak)
1. Water sensor tại bất kỳ zone nào detect nước
2. Sau **3 giây** xác nhận → Kích hoạt cảnh báo
3. Van tự động đóng, buzzer kêu

#### 🟡 Rò rỉ ẩn (Hidden Leak)
1. Tất cả zones đều khô (không có rò rỉ trực tiếp)
2. Flow meter > 22% (vẫn có nước chảy)
3. Sau **15 giây** liên tục → Kích hoạt cảnh báo
4. Có thể do rò rỉ trong ống nước/tường

### Điều khiển từ Dashboard

| Nút | Chức năng |
|-----|-----------|
| 🔓 **Open** | Mở van (manual mode) |
| 🔒 **Close** | Đóng van (manual mode) |
| ✨ **Auto** | Chuyển về chế độ tự động |
| 🔕 **Tắt chuông** | Tắt buzzer (giữ nguyên trạng thái van) |
| 🔄 **Reset** | Xoá trạng thái cảnh báo |
| 🔊 **Test Buzzer** | Kiểm tra buzzer |
| 💡 **Test LEDs** | Kiểm tra 3 LED |
| ⚡ **Test Valve** | Kiểm tra relay/van |

---

## 📡 MQTT API

### Topics

| Topic | Direction | Description |
|-------|-----------|-------------|
| `wokwi-waterleak-tantai/data` | ESP → Web | Sensor data (1Hz) |
| `wokwi-waterleak-tantai/status` | ESP → Web | System status (30s) |
| `wokwi-waterleak-tantai/event` | ESP → Web | Events/alerts |
| `wokwi-waterleak-tantai/command` | Web → ESP | Control commands |
| `wokwi-waterleak-tantai/config` | Web → ESP | Configuration |

### Data Payload
```json
{
  "zones": [0, 0, 0, 0],
  "directLeak": false,
  "hiddenLeak": false,
  "alarmActive": false,
  "flowPct": 15,
  "flowRaw": 614,
  "relayShut": false,
  "manualMode": false,
  "buzzerMuted": false,
  "uptime": 3600,
  "rssi": -45,
  "hiddenProgress": 0
}
```

### Command Examples
```json
// Acknowledge alarm
{"ack": true}

// Valve control
{"valve": "open"}
{"valve": "close"}
{"valve": "auto"}

// System reset
{"reset": true}

// Test devices
{"test": "buzzer"}
{"test": "leds"}
{"test": "valve"}
```

### Config Payload
```json
{
  "hiddenThreshold": 900,
  "hiddenConfirmMs": 15000,
  "directConfirmMs": 3000,
  "publishInterval": 1000,
  "buzzerEnabled": true,
  "autoShutoff": true
}
```

---

## 🎨 Customization

### Thay đổi MQTT Broker
```cpp
// sketch.ino
const char* MQTT_HOST = "your-broker.com";
const int   MQTT_PORT = 1883;
```

```javascript
// app.js
const MQTT_BROKER = "wss://your-broker.com:8084/mqtt";
```

### Thay đổi Topics
```cpp
// sketch.ino
const char* TOPIC_DATA = "your-custom-topic/data";
```

```javascript
// app.js
const TOPICS = {
  DATA: "your-custom-topic/data",
  // ...
};
```

### Thay đổi ngưỡng mặc định
```cpp
// sketch.ino - trong struct Config
int hiddenThreshold     = 900;      // ADC threshold
int hiddenConfirmMs     = 15000;    // 15 seconds
int directConfirmMs     = 3000;     // 3 seconds
```

---

## 🔧 Troubleshooting

### ESP32 không kết nối WiFi
- Kiểm tra SSID/password
- Đảm bảo router trong tầm WiFi
- Reset ESP32 và chờ 30 giây

### Dashboard không nhận data
- Kiểm tra Console (F12) xem lỗi MQTT
- Đảm bảo broker online: `broker.emqx.io`
- Kiểm tra topic name match giữa ESP32 và web

### Cảnh báo liên tục sai
- Kiểm tra water sensor có bị ẩm
- Tăng `directConfirmMs` nếu sensor nhạy
- Kiểm tra dây kết nối có lỏng

---

## 📂 Cấu trúc Project

```
IOT/
├── sketch.ino      # Code ESP32 chính
├── index.html      # Dashboard web UI
├── app.js          # Dashboard logic (MQTT, charts)
├── diagram.json    # Wokwi simulator schematic
├── libraries.txt   # Required Arduino libraries
└── README.md       # Documentation
```

---

## 👨‍💻 Thông tin tác giả

| Thông tin | Chi tiết |
|-----------|----------|
| **Họ tên** | Trần Tấn Tài |
| **Môn học** | Internet of Things (IoT) |

---

<div align="center">

**Đồ án môn học IoT - Hệ thống giám sát rò rỉ nước**

**© 2025 Trần Tấn Tài**

</div>
