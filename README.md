# 📺 ESP32 OLED Web Message Display

Send custom text messages to an OLED display via a Wi-Fi web interface running on an ESP32.

![ESP32](https://img.shields.io/badge/ESP32-WROOM--32-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Arduino](https://img.shields.io/badge/Arduino-IDE-00979D)

## Features

- **Wi-Fi Web Server** — Access via browser on your local network
- **Real-time OLED Display** — Messages appear instantly on the SSD1306
- **8 Bitmap Icons** — Heart, Star, Sun, Music, Bell, Check, WiFi
- **Word-Wrap** — Text wraps at word boundaries (no hyphenation)
- **UTF-8 Support** — Accented characters auto-converted for OLED
- **Glassmorphism UI** — Dark-themed, responsive web interface
- **Self-Contained** — All libraries bundled in `lib/` folder

## Wiring

```
ESP32-WROOM-32          SSD1306 OLED 128x64
┌──────────────┐        ┌──────────────────┐
│          3V3 ├────────┤ VCC              │
│          GND ├────────┤ GND              │
│   GPIO21 SDA ├────────┤ SDA              │
│   GPIO22 SCL ├────────┤ SCL              │
└──────────────┘        └──────────────────┘
```

## Quick Start

### 1. Install Libraries

All dependencies are bundled in `lib/`. **No internet needed.**

**Windows (one-click):**
```
Double-click install_libraries.bat
```

**Manual (any OS):**

Copy these folders from `lib/` to your Arduino `libraries/` folder:

| Library | Version | Path |
|---|---|---|
| Adafruit SSD1306 | 2.5.16 | `lib/Adafruit_SSD1306/` |
| Adafruit GFX | 1.12.5 | `lib/Adafruit_GFX_Library/` |
| Adafruit BusIO | 1.17.4 | `lib/Adafruit_BusIO/` |

### 2. Configure Wi-Fi

```bash
# Copy the template
cp credentials_example.h credentials.h

# Edit credentials.h with your Wi-Fi SSID and password
```

> ⚠️ `credentials.h` is gitignored and will **never** be committed.

### 3. Upload

1. Open `ESP32_OLED_WebMessage.ino` in Arduino IDE
2. Select Board: **ESP32 Dev Module**
3. Select Port: your ESP32 COM port
4. Click **Upload**

> If you get a boot mode error, hold the **BOOT** button while pressing **EN/RST**, then release BOOT and click Upload.

### 4. Use

1. Open Serial Monitor (115200 baud) → note the IP address
2. Open `http://<IP>` in your browser
3. Choose an icon, type a message, and click **Enviar**
4. Watch it appear on the OLED! 🚀

## Project Structure

```
ESP32_OLED_WebMessage/
├── ESP32_OLED_WebMessage.ino   # Main sketch
├── credentials.h               # Your Wi-Fi credentials (gitignored)
├── credentials_example.h       # Template for credentials
├── install_libraries.bat       # One-click library installer (Windows)
├── .gitignore
├── README.md
└── lib/                        # Bundled libraries (no internet needed)
    ├── Adafruit_SSD1306/       # OLED driver
    ├── Adafruit_GFX_Library/   # Graphics primitives
    └── Adafruit_BusIO/         # I2C/SPI abstraction
```

## Board Requirements

- **Board:** ESP32 Dev Module (ESP-WROOM-32)
- **Board Package:** `esp32` by Espressif Systems (via Boards Manager)
- **Display:** SSD1306 128×64 OLED (I2C, address 0x3C)

## License

MIT — Use freely for personal and commercial projects.
