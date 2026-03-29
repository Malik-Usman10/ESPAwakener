# ESPAwakener

An ESP32 application that provides a lightweight HTTP web server with a modern dark-themed UI for configuring and managing Wake-on-LAN (WoL) devices.

** Expose it to Public Internet at your own risk **

# Images

![ESPAwakener](assets/ESPAwakener.png)

## Features

- **Web-based Configuration UI** - Dark-themed, responsive interface for managing WoL devices
- **Wi-Fi Management** - Scan networks, connect to Wi-Fi, or run as an access point
- **Magic Packet Scheduling** - Configure and send WoL magic packets to multiple devices
- **System Monitoring** - View ESP32 chip info, memory usage, and uptime
- **Persistent Storage** - All configurations saved to NVS (Non-Volatile Storage)

## Prerequisites
ESP-IDF Need To be Installed For the Build & Flash the firmware on the ESP32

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

## Web UI

Access the web interface at:
- **AP Mode**: `http://192.168.4.1`

## Development

### Local Build (without Docker)

Requires ESP-IDF installed locally:

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash
idf.py -p /dev/ttyUSB0 monitor
```
## License

MIT
