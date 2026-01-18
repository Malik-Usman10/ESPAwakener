# ESPAwakener

A production-ready ESP32 application that provides a lightweight HTTP web server with a modern dark-themed UI for configuring and managing Wake-on-LAN (WoL) devices.

## Features

- **Web-based Configuration UI** - Dark-themed, responsive interface for managing WoL devices
- **Wi-Fi Management** - Scan networks, connect to Wi-Fi, or run as an access point
- **Magic Packet Scheduling** - Configure and send WoL magic packets to multiple devices
- **System Monitoring** - View ESP32 chip info, memory usage, and uptime
- **Persistent Storage** - All configurations saved to NVS (Non-Volatile Storage)
- **Minimal Dependencies** - Plain HTML/CSS/JS frontend, no heavy frameworks

## Project Structure

```
├── main/                    # Application entry point
├── components/
│   ├── http_server/        # HTTP server and API handlers
│   ├── wifi_manager/       # Wi-Fi connectivity management
│   ├── wol_manager/        # Wake-on-LAN packet handling
│   ├── nvs_storage/        # Non-volatile storage wrapper
│   ├── system_info/        # System information utilities
│   └── json/               # JSON helper utilities
├── frontend/               # Web UI (HTML/CSS/JS)
└── CMakeLists.txt         # Build configuration
```

## Prerequisites

- Docker installed on your system
- ESP32 development board
- USB cable for flashing

## Installation & Build

### Using ESP-IDF Docker Container

1. **Clone the repository**
   ```bash
   git clone <repository-url>
   cd espawakener
   ```

2. **Build the project**
   ```bash
   docker run --rm -v $(pwd):/project -w /project espressif/idf:latest idf.py build
   ```

3. **Flash to ESP32**
   ```bash
   docker run --rm -v $(pwd):/project -w /project --device=/dev/ttyUSB0 espressif/idf:latest idf.py -p /dev/ttyUSB0 flash
   ```

4. **Monitor serial output**
   ```bash
   docker run --rm -v $(pwd):/project -w /project --device=/dev/ttyUSB0 espressif/idf:latest idf.py -p /dev/ttyUSB0 monitor
   ```

### Combined Build & Flash
```bash
docker run --rm -v $(pwd):/project -w /project --device=/dev/ttyUSB0 espressif/idf:latest idf.py -p /dev/ttyUSB0 build flash monitor
```

### Notes for Docker Usage

- Replace `/dev/ttyUSB0` with your ESP32's serial port (e.g., `/dev/ttyACM0` on some systems, `COM3` on Windows)
- On Linux, you may need to add your user to the `dialout` group: `sudo usermod -aG dialout $USER`
- On macOS, use `/dev/tty.usbserial-*` or `/dev/cu.usbserial-*`
- On Windows with WSL2, ensure USB passthrough is configured

## Configuration

### Default Settings

- **AP SSID**: `ESPAwakener`
- **AP Password**: `12345678`
- **HTTP Port**: `80`

### Customization

Edit `main/include/app_config.h` to customize application settings.

## API Endpoints

- `GET /api/system/info` - System information
- `GET /api/wifi/scan` - Scan available Wi-Fi networks
- `POST /api/wifi/connect` - Connect to Wi-Fi
- `POST /api/ap/config` - Configure access point
- `POST /api/wol/add` - Add WoL device
- `DELETE /api/wol/remove` - Remove WoL device
- `POST /api/wol/send` - Send magic packet
- `POST /api/system/reboot` - Reboot ESP32

## Web UI

Access the web interface at:
- **STA Mode**: `http://<esp32-ip>`
- **AP Mode**: `http://192.168.4.1`

## Development

### Local Build (without Docker)

Requires ESP-IDF installed locally:

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash
idf.py -p /dev/ttyUSB0 monitor
```

### Clean Build

```bash
docker run --rm -v $(pwd):/project -w /project espressif/idf:latest idf.py fullclean
docker run --rm -v $(pwd):/project -w /project espressif/idf:latest idf.py build
```

## Troubleshooting

**Port already in use**: Change the HTTP port in `app_config.h`

**Wi-Fi connection fails**: Check SSID/password and ensure the network is in range

**Docker permission denied**: Add your user to docker group: `sudo usermod -aG docker $USER`

## License

MIT
