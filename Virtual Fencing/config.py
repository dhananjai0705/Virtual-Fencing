# ──────────────────────────────────────────────
# Virtual Fencing — Configuration
# ──────────────────────────────────────────────

# MODE: "SIMULATOR" (no hardware) or "HARDWARE" (real LoRa on RPi)
MODE = "HARDWARE"

# ── Gateway Type (only used when MODE = "HARDWARE") ──
# Options: "USB_BRIDGE" (ESP8266 Gateway via USB) or "SPI" (Direct LoRa on RPi SPI)
GATEWAY_TYPE = "USB_BRIDGE"  # Change to "SPI" if using RPi SPI directly

# ── Map Defaults ──
DEFAULT_CENTER_LAT = 17.387375
DEFAULT_CENTER_LON = 78.490608
DEFAULT_ZOOM = 17

# ── Default Fence (polygon around center, ~100m square) ──
# List of [lat, lon] vertices. Dashboard can override at runtime.
DEFAULT_FENCE = [
    [17.3878, 78.4901],
    [17.3878, 78.4911],
    [17.3869, 78.4911],
    [17.3869, 78.4901],
]

# ── Simulator Settings ──
SIMULATOR_INTERVAL = 10.0       # seconds between fake GPS updates
SIMULATOR_NODE_NAME = "NODE_A"

# ── LoRa Hardware Settings (RPi SX1278 via SPI) ──
LORA_FREQUENCY = 433E6          # 433 MHz
LORA_SPI_BUS = 0
LORA_SPI_DEVICE = 0
LORA_CS_PIN = 8                 # GPIO 8 (CE0)
LORA_RESET_PIN = 25             # GPIO 25
LORA_DIO0_PIN = 24              # GPIO 24

# ── USB Gateway Settings (ESP8266 Bridge) ──
GATEWAY_USB_PORT = "/dev/ttyUSB0"  # RPi: USB port where ESP8266 is connected
                                     # Windows: "COM3", "COM4", etc.
                                     # Mac: "/dev/tty.usbserial-*"
GATEWAY_USB_BAUD = 115200           # Must match firmware (115200)

# ── Server Settings ──
HOST = "0.0.0.0"
PORT = 8000

# ── Database ──
DATABASE_PATH = "virtual_fencing.db"
