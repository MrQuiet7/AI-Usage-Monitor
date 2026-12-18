# AI Usage Monitor

\<p align="center">   \<img src="images/ai-usage-monitor.jpg" alt="AI Usage Monitor" width="100%"> \</p>

\<p align="center">   \<strong>An analog hardware monitor for AI usage limits.\</strong>   \<br>   Built with ESP32-C3, Python, and a vintage-style analog panel meter. \</p>

\<p align="center">   \<a href="YOUR_PRINTABLES_LINK">3D Printable Enclosure\</a>   ·   \<a href="#mac-server-setup">Setup Guide\</a>   ·   \<a href="#hardware">Hardware\</a> \</p>

---

## Overview

AI Usage Monitor is a small hardware project that displays remaining AI usage through a physical analog gauge.

Instead of relying on a screen or dashboard, the project uses an analog panel meter to provide a simple, always-visible representation of remaining usage.

A Mac acts as a local bridge between CodexBar and the ESP32. A lightweight Python server retrieves usage information and makes it available over the local Wi-Fi network.

The ESP32 reads this information and controls the gauge using PWM. An orange LED provides a low-usage warning.

## Features

- Analog gauge displaying remaining usage.
- Local Python server running on macOS.
- ESP32-C3-based hardware.
- Wireless communication over local Wi-Fi.
- Automatic server startup using macOS LaunchAgent.
- Orange LED warning for low remaining usage.
- 3D-printable enclosure.

## Hardware

- ESP32-C3 Super Mini
- Analog panel meter
- Orange LED
- 2N2222 NPN transistor
- 1 kΩ base resistor
- 220 Ω LED resistor
- USB-C power supply
- Custom 3D-printed enclosure

## System Architecture

```text
CodexBar
   |
   v
Mac
Python HTTP Server
   |
   | Local Wi-Fi
   v
ESP32-C3
   |
   +---- Analog Gauge (PWM)
   |
   +---- Warning LED
```

## 3D Printed Enclosure

The enclosure was designed specifically for this project.

**3D model and printable files:**

[View the model on Printables](YOUR_PRINTABLES_LINK)

## Arduino Firmware

The ESP32 firmware is available in:

`esp32/AI-Usage-Monitor.ino`

The firmware handles Wi-Fi connectivity, communication with the Mac server, gauge movement, and LED warnings.

### ESP32-C3 Wi-Fi Configuration

The firmware uses a reduced Wi-Fi transmit power:

```cpp
WiFi.setTxPower(WIFI_POWER_8_5dBm);
```

This sets the ESP32-C3 Wi-Fi transmission power to approximately 8.5 dBm instead of using a higher default power level.

The setting was chosen during hardware testing to reduce unnecessary radio transmission power and improve the stability of this particular setup.

The value can be adjusted depending on the board, router distance, and network conditions.

**Note:** This is a project-specific configuration, not a mandatory setting for every ESP32-C3 board.

---

# Mac Server Setup

The Mac acts as a local bridge between CodexBar and the ESP32.

The Python server runs locally on macOS and provides usage information through an HTTP endpoint.

You do not need to download a separate server package from this repository. You will create the server files directly on your own Mac by following the instructions below.

## 1. Requirements

- macOS
- Python 3
- CodexBar CLI
- ESP32 and Mac connected to the same Wi-Fi network

## 2. Configure CodexBar

Install CodexBar and make sure its CLI is available.

Check the installation:

```bash
which codexbar
```

The original development setup used:

```text
/opt/homebrew/bin/codexbar
```

Make sure CodexBar is authenticated and can retrieve your usage information before continuing.

## 3. Create the project directory

Open Terminal:

```bash
mkdir -p ~/AI-Usage-Monitor
cd ~/AI-Usage-Monitor
```

## 4. Configure the API token

Generate a private random token:

```bash
python3 -c 'import secrets,pathlib; p=pathlib.Path(".env"); p.write_text("AI_USAGE_TOKEN="+secrets.token_urlsafe(32)+"\n"); p.chmod(0o600)'
```

Load the token into your Terminal session:

```bash
set -a
source .env
set +a
```

Keep this token private. It must also be configured in your ESP32 firmware.

Never upload your `.env` file or private token to GitHub.

## 5. Create the Python server

Create a file named:

```text
server.py
```

inside:

```text
~/AI-Usage-Monitor/
```

The server is responsible for:

- Retrieving usage information from CodexBar.
- Refreshing the information periodically.
- Providing a local HTTP endpoint.
- Authenticating requests using the private token.
- Returning usage information in JSON format.

The server listens on port `8765`.

The API endpoint is:

```text
http://MAC_IP:8765/usage?token=YOUR_TOKEN
```

The server implementation and its configuration are local to your Mac and are not included in this repository.

## 6. Run the server

From Terminal:

```bash
cd ~/AI-Usage-Monitor

set -a
source .env
set +a

python3 server.py
```

## 7. Find your Mac's local IP address

Run:

```bash
ipconfig getifaddr en0
```

Your Mac's local IP address will be displayed.

For example:

```text
192.168.1.8
```

Use your actual IP address in the ESP32 firmware.

### Important: Reserve a Static IP for Your Mac

Your router may assign a different local IP address to your Mac after reconnecting to Wi-Fi or restarting the router.

If the Mac's IP changes, the ESP32 may no longer be able to find the Python server.

To prevent this, configure a **DHCP Reservation** in your router settings.

Reserve a fixed local IP address for your Mac using its Wi-Fi MAC address.

This ensures that:

- Your Mac receives the same local IP address after reconnecting.
- The ESP32 can continue using the same server address.
- Communication can recover automatically after network interruptions, provided both devices reconnect successfully.

This is a router-side configuration, not a static IP setting inside macOS.

## 8. Test the API

Replace the example IP and token with your own values:

```bash
curl "http://192.168.1.8:8765/usage?token=YOUR_TOKEN"
```

A successful response should return JSON data containing the latest usage information.

Example:

```json
{
  "status": "ok",
  "provider": "codex",
  "usedPercent": 59,
  "remainingPercent": 41,
  "resetsAt": "2026-12-29T10:52:45Z"
}
```

## 9. Configure Automatic Startup

To make the server run automatically in the background, macOS LaunchAgent can be used.

Create a startup script:

```text
~/AI-Usage-Monitor/start_server.sh
```

Make it executable:

```bash
chmod +x ~/AI-Usage-Monitor/start_server.sh
```

Create a LaunchAgent configuration:

```text
~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

The LaunchAgent should:

- Start the Python server when you log in.
- Keep the server running.
- Restart it if the process exits.
- Write output and error logs for troubleshooting.

Validate the configuration:

```bash
plutil -lint ~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

Load it:

```bash
launchctl bootstrap gui/$(id -u) ~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

Check its status:

```bash
launchctl print gui/$(id -u)/com.hossein.aiusagemonitor
```

## 10. Troubleshooting

| Problem                   | Possible solution             |
| ------------------------- | ----------------------------- |
| ESP32 cannot connect      | Check Mac IP and Wi-Fi        |
| API authentication fails  | Check the token               |
| Server does not start     | Check Python path and logs    |
| CodexBar returns an error | Check CodexBar authentication |
| Mac IP changes            | Configure DHCP reservation    |
| Server stops unexpectedly | Check LaunchAgent status      |

### Useful commands

Check the Mac IP:

```bash
ipconfig getifaddr en0
```

Check whether port 8765 is occupied:

```bash
lsof -i :8765
```

View server logs:

```bash
tail -f /tmp/ai-usage-monitor.log
```

View error logs:

```bash
tail -f /tmp/ai-usage-monitor-error.log
```

---

## Security

- Do not publish your `.env` file.
- Never commit private authentication tokens.
- Do not expose port `8765` directly to the public internet.
- Keep the server on a trusted local network.
- Use a unique random token for your installation.

## Notes

The Mac must remain powered on, connected to the local network, and authenticated with CodexBar for the monitor to receive updated information.

The ESP32 and Mac communicate over the local network. The project does not require the ESP32 to connect directly to an external AI service.

## License

This project is licensed under the MIT License. See the `LICENSE` file for details.
