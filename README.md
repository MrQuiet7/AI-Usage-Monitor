# AI Usage Monitor

\<p align="center">   \<img src="images/ai-usage-monitor.jpg" alt="AI Usage Monitor" width="100%"> \</p>

\<p align="center">   \<strong>An analog hardware monitor for AI usage limits.\</strong>   \<br>   Built with ESP32-C3, Python, and an analog panel meter. \</p>

\<p align="center">
&#x20; \<a href="YOUR_PRINTABLES_LINK">3D Printable Enclosure\</a>
&#x20; ·
&#x20; \<a href="#mac-server-setup">Setup Guide\</a>
&#x20; ·
&#x20; \<a href="#hardware">Hardware\</a>
\</p>

---

## Overview

AI Usage Monitor is a small hardware project that displays remaining AI usage through a physical analog gauge.

Instead of relying on a screen or dashboard, the project uses an analog panel meter to provide a simple, always-visible representation of remaining usage.

A Mac acts as a local bridge between CodexBar and the ESP32. A lightweight Python server retrieves usage information and makes it available over the local Wi-Fi network.

The ESP32 reads this information and controls the gauge using PWM. An orange LED provides a low-usage warning.

## Features

- Analog gauge displaying remaining AI usage.
- Local Python server running on macOS.
- ESP32-C3-based hardware.
- Wireless communication over local Wi-Fi.
- Automatic server startup using macOS LaunchAgent.
- Orange LED warning for low remaining usage.
- Custom 3D-printed enclosure.

---

# Hardware

## Bill of Materials (BOM)

| Component                   | Quantity | Description                   |
| --------------------------- | -------: | ----------------------------- |
| ESP32-C3 Super Mini         |        1 | Main controller               |
| Analog panel meter          |        1 | Analog usage indicator        |
| Orange LED                  |        1 | Low-usage warning             |
| 2N2222 NPN transistor       |        1 | LED switching                 |
| 1 kΩ resistor               |        1 | Transistor base resistor      |
| 220 Ω resistor              |        1 | LED current-limiting resistor |
| USB-C 5V power supply       |        1 | Power source                  |
| Custom 3D-printed enclosure |        1 | Project enclosure             |

Additional wiring, connectors, and prototyping materials may be required depending on the assembly method.

## ESP32-C3 Super Mini Pinout

The project uses the following GPIO connections:

| ESP32-C3 Pin | Connected To                     | Function           |
| ------------ | -------------------------------- | ------------------ |
| GPIO4        | Analog meter (+)                 | Gauge PWM output   |
| GPIO5        | 1 kΩ resistor → 2N2222 Base      | LED control signal |
| GND          | Meter (−) and transistor Emitter | Common ground      |
| 5V / VBUS    | LED resistor                     | LED power supply   |

**Important:** ESP32 GPIO pins operate at 3.3V logic. Never connect the 5V supply directly to a GPIO pin.

Board labels and physical pin positions may vary between ESP32-C3 Super Mini manufacturers. Identify the GPIO numbers printed on your specific board rather than relying only on physical pin position.

## Wiring Guide

### 1. Analog Gauge

The analog panel meter is controlled directly by the ESP32 using PWM.

| Gauge Connection | ESP32 Connection |
| ---------------- | ---------------- |
| Positive (+)     | GPIO4            |
| Negative (−)     | GND              |

The meter is driven directly from GPIO4 in this build. No external transistor is used for the gauge.

The firmware controls the gauge position by changing the PWM duty cycle.

### 2. Orange Warning LED

The warning LED is driven using a 2N2222 NPN transistor as a low-side switch.

This keeps the LED current away from the ESP32 GPIO pin.

**Connections:**

| Component Pin                | Connection      |
| ---------------------------- | --------------- |
| ESP32 GPIO5                  | 1 kΩ resistor   |
| Other side of 1 kΩ resistor  | 2N2222 Base     |
| 2N2222 Emitter               | GND             |
| 2N2222 Collector             | LED Cathode (−) |
| LED Anode (+)                | 220 Ω resistor  |
| Other side of 220 Ω resistor | 5V              |

The ESP32 ground and the 5V power supply ground must be connected together.

### LED Circuit Diagram

```text
              +5V
               |
             220Ω
               |
               |
          LED Anode (+)
               |
             LED
               |
          LED Cathode (-)
               |
               |
          Collector
             |
          2N2222
             |
          Emitter
             |
             |
            GND


ESP32 GPIO5
     |
    1kΩ
     |
    Base
```

### 3. Common Ground

All ground connections must be electrically connected:

```text
ESP32 GND
    |
    +------ Analog Meter (-)
    |
    +------ 2N2222 Emitter
    |
    +------ 5V Power Supply GND
```

**Important assembly notes:**

- Always use the 1 kΩ resistor between GPIO5 and the transistor Base.
- Do not connect the LED directly to GPIO5.
- Use a 220 Ω current-limiting resistor with the LED.
- Check the exact 2N2222 pinout from the datasheet for your transistor manufacturer and package. Pin arrangements can differ.
- The 5V supply powers the LED circuit, not the ESP32 GPIO.
- Disconnect power before changing wiring.

---

# 3D Printed Enclosure

The enclosure was designed specifically for this project.

**3D model and printable files:**

[View the model on Printables](YOUR_PRINTABLES_LINK)

---

# Arduino Firmware

The ESP32 firmware is available in:

`esp32/AI-Usage-Monitor.ino`

The firmware handles Wi-Fi connectivity, communication with the Mac server, gauge movement, and LED warnings.

### ESP32-C3 Wi-Fi Configuration

The firmware uses the following Wi-Fi transmit power setting:

```cpp
WiFi.setTxPower(WIFI_POWER_8_5dBm);
```

This configures the ESP32-C3 Wi-Fi transmission power to approximately 8.5 dBm.

This value was selected during hardware testing for this particular setup. It is not a mandatory setting for every ESP32-C3 project. Wi-Fi range and stability should be tested according to the board, router distance, and network environment.

---

# Mac Server Setup

The Mac acts as a local bridge between CodexBar and the ESP32.

The Python server retrieves usage information from CodexBar and provides it through a local HTTP endpoint.

You do not need to download a separate server package from this repository. All server files are created locally on your own Mac using Terminal.

## 1. Requirements

- A Mac running macOS
- Python 3
- CodexBar CLI
- ESP32 connected to the same local Wi-Fi network

## 2. Configure CodexBar

Install CodexBar and make sure its CLI is available.

Check its installation:

```bash
which codexbar
```

The original development setup used:

```text
/opt/homebrew/bin/codexbar
```

Make sure CodexBar is authenticated and can retrieve your usage information before continuing.

Test the command:

```bash
codexbar usage --format json
```

It should return JSON data containing your usage information.

## 3. Create the project directory

Open Terminal:

```bash
mkdir -p ~/AI-Usage-Monitor
cd ~/AI-Usage-Monitor
```

## 4. Configure the API token

The server uses a private token to authenticate requests from the ESP32.

Generate a random token and save it in a local `.env` file:

```bash
python3 -c 'import secrets,pathlib; p=pathlib.Path(".env"); p.write_text("AI_USAGE_TOKEN="+secrets.token_urlsafe(32)+"\n"); p.chmod(0o600)'
```

Load the token into your current Terminal session:

```bash
set -a
source .env
set +a
```

Keep this token private. It must also be configured in your ESP32 firmware.

**Never upload `.env` or your private token to GitHub.**

## 5. Create the Python server

Create a new file:

```bash
nano ~/AI-Usage-Monitor/server.py
```

Paste the following code into the file:

```python
import json
import os
import subprocess
import threading
import time

from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs


HOST = "0.0.0.0"
PORT = 8765

UPDATE_INTERVAL = 60
COMMAND_TIMEOUT = 20

CODEXBAR_PATH = os.environ.get(
    "CODEXBAR_PATH",
    "/opt/homebrew/bin/codexbar"
)

API_TOKEN = os.environ.get("AI_USAGE_TOKEN")

cache = None
last_error = None

cache_lock = threading.Lock()


def utc_now():
    return datetime.now(timezone.utc).isoformat()


def fetch_usage():

    result = subprocess.run(
        [
            CODEXBAR_PATH,
            "usage",
            "--format",
            "json"
        ],
        capture_output=True,
        text=True,
        timeout=COMMAND_TIMEOUT,
        check=True
    )

    payload = json.loads(result.stdout)

    if not isinstance(payload, list):
        raise ValueError("Unexpected CodexBar JSON format")

    codex_data = next(
        (
            item for item in payload
            if item.get("provider") == "codex"
        ),
        None
    )

    if codex_data is None:
        raise ValueError("Codex provider not found")

    primary = codex_data["usage"]["primary"]

    used_percent = float(primary["usedPercent"])
    remaining_percent = 100.0 - used_percent

    return {
        "status": "ok",
        "provider": "codex",
        "usedPercent": round(used_percent, 2),
        "remainingPercent": round(remaining_percent, 2),
        "resetsAt": primary.get("resetsAt"),
        "resetDescription": primary.get("resetDescription"),
        "updatedAt": codex_data.get("updatedAt"),
        "fetchedAt": utc_now()
    }


def update_usage():

    global cache, last_error

    try:

        new_data = fetch_usage()

        with cache_lock:
            cache = new_data
            last_error = None

        print(
            "Usage:",
            new_data["usedPercent"],
            "% | Remaining:",
            new_data["remainingPercent"],
            "%",
            flush=True
        )

    except Exception as error:

        with cache_lock:
            last_error = str(error)

        print(
            "Update error:",
            error,
            flush=True
        )


def update_loop():

    while True:

        update_usage()

        time.sleep(UPDATE_INTERVAL)


class UsageHandler(BaseHTTPRequestHandler):

    def send_json(self, status_code, data):

        body = json.dumps(data).encode("utf-8")

        self.send_response(status_code)

        self.send_header(
            "Content-Type",
            "application/json"
        )

        self.send_header(
            "Content-Length",
            str(len(body))
        )

        self.send_header(
            "Cache-Control",
            "no-store"
        )

        self.end_headers()

        self.wfile.write(body)

    def do_GET(self):

        parsed = urlparse(self.path)

        if parsed.path != "/usage":

            self.send_json(
                404,
                {"error": "Not found"}
            )

            return

        params = parse_qs(parsed.query)

        supplied_token = params.get("token", [None])[0]

        if not API_TOKEN or supplied_token != API_TOKEN:

            self.send_json(
                401,
                {"error": "Unauthorized"}
            )

            return

        with cache_lock:

            current_data = (
                cache.copy() if cache else None
            )

            current_error = last_error

        if current_data is None:

            self.send_json(
                503,
                {
                    "status": "error",
                    "error": current_error or "Usage data unavailable"
                }
            )

            return

        if current_error:
            current_data["lastError"] = current_error

        self.send_json(
            200,
            current_data
        )

    def log_message(self, format, *args):

        print(
            "%s - %s" % (
                self.address_string(),
                format % args
            ),
            flush=True
        )


def main():

    if not API_TOKEN:

        raise RuntimeError(
            "AI_USAGE_TOKEN is not configured"
        )

    updater = threading.Thread(
        target=update_loop,
        daemon=True
    )

    updater.start()

    server = ThreadingHTTPServer(
        (HOST, PORT),
        UsageHandler
    )

    print(
        f"AI Usage Monitor server running on {HOST}:{PORT}",
        flush=True
    )

    server.serve_forever()


if __name__ == "__main__":
    main()
```

Save the file:

- Press `Control + O`
- Press `Enter`
- Press `Control + X`

The server now has the following responsibilities:

- Runs `codexbar usage --format json`.
- Refreshes usage information every 60 seconds.
- Reads the Codex usage percentage.
- Calculates remaining usage.
- Stores the latest successful result in memory.
- Serves the information through an HTTP endpoint.
- Requires a private token for every API request.

The server uses Python's standard library, so no additional Python packages are required.

## 6. Run the server manually

Run:

```bash
cd ~/AI-Usage-Monitor

set -a
source .env
set +a

python3 server.py
```

You should see a message similar to:

```text
AI Usage Monitor server running on 0.0.0.0:8765
Usage: 59.0 % | Remaining: 41.0 %
```

Keep this Terminal window open while testing.

## 7. Find your Mac's local IP address

Open another Terminal window and run:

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

A successful request should return JSON data similar to:

```json
{
  "status": "ok",
  "provider": "codex",
  "usedPercent": 59,
  "remainingPercent": 41,
  "resetsAt": "2026-12-29T10:52:45Z",
  "resetDescription": "Dec 29 at 2:22 PM",
  "updatedAt": null,
  "fetchedAt": "2026-12-18T..."
}
```

The actual values depend on your Codex usage.

If the request returns HTTP 401, check your token.

If it returns HTTP 503, check the server output and CodexBar authentication.

---

# Automatic Startup on macOS

The server can run automatically in the background using macOS LaunchAgent.

This allows it to start when you log in and restart if the process exits.

## 9. Create the startup script

Create:

```bash
nano ~/AI-Usage-Monitor/start_server.sh
```

Paste:

```bash
#!/bin/zsh

export PATH="/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin"

cd "$HOME/AI-Usage-Monitor" || exit 1

set -a
source .env
set +a

exec "$(command -v python3)" server.py
```

Save and exit.

Make the script executable:

```bash
chmod +x ~/AI-Usage-Monitor/start_server.sh
```

If Python is installed in a non-standard location, make sure its directory is included in PATH.

## 10. Create the LaunchAgent

Create the LaunchAgents directory:

```bash
mkdir -p ~/Library/LaunchAgents
```

Create the configuration file:

```bash
nano ~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

Paste:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN"
"http://www.apple.com/DTDs/PropertyList-1.0.dtd">

<plist version="1.0">
<dict>

    <key>Label</key>
    <string>com.hossein.aiusagemonitor</string>

    <key>ProgramArguments</key>
    <array>
        <string>/bin/zsh</string>
        <string>-lc</string>
        <string>exec "$HOME/AI-Usage-Monitor/start_server.sh"</string>
    </array>

    <key>RunAtLoad</key>
    <true/>

    <key>KeepAlive</key>
    <true/>

    <key>StandardOutPath</key>
    <string>/tmp/ai-usage-monitor.log</string>

    <key>StandardErrorPath</key>
    <string>/tmp/ai-usage-monitor-error.log</string>

</dict>
</plist>
```

Save and exit.

## 11. Validate and load the LaunchAgent

Validate the configuration:

```bash
plutil -lint ~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

Expected output:

```text
OK
```

Load the service:

```bash
launchctl bootstrap gui/$(id -u) ~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

Check its status:

```bash
launchctl print gui/$(id -u)/com.hossein.aiusagemonitor
```

The server should now start automatically when you log in.

## 12. Check server logs

View standard output:

```bash
tail -f /tmp/ai-usage-monitor.log
```

View errors:

```bash
tail -f /tmp/ai-usage-monitor-error.log
```

## 13. Restart or stop the service

Stop the service:

```bash
launchctl bootout gui/$(id -u)/com.hossein.aiusagemonitor
```

Start it again:

```bash
launchctl bootstrap gui/$(id -u) ~/Library/LaunchAgents/com.hossein.aiusagemonitor.plist
```

---

# Troubleshooting

| Problem                   | Possible solution                               |
| ------------------------- | ----------------------------------------------- |
| ESP32 cannot connect      | Check Mac IP and Wi-Fi                          |
| API authentication fails  | Check the token                                 |
| Server returns HTTP 503   | Check CodexBar and server logs                  |
| Server does not start     | Check Python path and LaunchAgent configuration |
| CodexBar returns an error | Check CodexBar authentication                   |
| Mac IP changes            | Configure DHCP reservation                      |
| Server stops unexpectedly | Check LaunchAgent status                        |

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

The source code and project materials are published for viewing and documentation purposes.

All rights reserved unless a separate license or written permission is provided by the author.

Commercial use, redistribution, or incorporation into commercial products is not authorized by the author.

For licensing inquiries, please contact the project author.
