# Virtual Fencing — USB LoRa Gateway Bridge Setup

## Overview

Instead of connecting SX1278 directly to Raspberry Pi via SPI (which was problematic), use a second ESP8266 as an intermediary:

```
ESP8266 (Animal Node)          ESP8266 (Gateway Bridge)       Raspberry Pi 5
   + SX1278 LoRa         LoRa           + SX1278 LoRa              
   + NEO-6M GPS    433 MHz              + USB Serial     Dashboard
                    ◄────────►                          Backend
                                      ◄────────USB────►
```

---

## Step 1: Flash Gateway ESP8266 (at your PC)

1. **Download** the gateway firmware: `firmware/gateway_esp8266.ino`

2. **In Arduino IDE:**
   - Go to **File** → **Open** → Select `gateway_esp8266.ino`
   - Select **Board**: NodeMCU 1.0 (ESP-12E Module)
   - Select **Port**: Your ESP8266's COM port
   - Click **Upload**

3. **Verify:**
   - Open Serial Monitor (115200 baud)
   - Should show:
     ```
     [*] Virtual Fencing — Gateway Bridge
     [OK] GATEWAY_1 Ready
     [OK] LoRa @ 433 MHz
     [OK] Listening for packets from animal node...
     ```

---

## Step 2: Wire Gateway ESP8266 to SX1278 (Same as Animal Node)

```
ESP8266 Pin    →  SX1278 LoRa
─────────────────────────────
D8 (GPIO15)    →  NSS
D1 (GPIO5)     →  RESET
D2 (GPIO4)     →  DIO0
D7 (GPIO13)    →  MOSI
D6 (GPIO12)    →  MISO
D5 (GPIO14)    →  SCK
3V3            →  VCC
GND            →  GND
```

**Make sure connections are SOLDERED securely** (not loose jumpers).

---

## Step 3: Connect Gateway ESP8266 to Raspberry Pi via USB

1. **Use a standard micro-USB data cable** (NOT charge-only)

2. **Plug one end into:**
   - ESP8266 micro-USB port

3. **Plug other end into:**
   - Raspberry Pi 5 USB port (any blue USB 3.0 port)

4. **On RPi, find the USB port name:**
   ```bash
   ls /dev/ttyUSB*
   ```
   
   Should show something like:
   ```
   /dev/ttyUSB0
   /dev/ttyUSB1
   ```
   
   Note which one appears.

---

## Step 4: Update config.py on RPi

```bash
nano config.py
```

**Make these changes:**

```python
# Change from SIMULATOR to HARDWARE
MODE = "HARDWARE"

# Set gateway type to USB
GATEWAY_TYPE = "USB_BRIDGE"

# Set USB port (from Step 3 output)
GATEWAY_USB_PORT = "/dev/ttyUSB0"  # Or "/dev/ttyUSB1" if that's your port

# Baud rate (must match firmware)
GATEWAY_USB_BAUD = 115200
```

**Save:** Ctrl+X → Y → Enter

---

## Step 5: Install pyserial (Python USB Library)

```bash
source venv/bin/activate
pip install pyserial
```

---

## Step 6: Start the System

On RPi:

```bash
source venv/bin/activate
python run.py --hardware
```

**Expected output:**

```
Mode: HARDWARE
Gateway Type: USB_BRIDGE
Dashboard: http://localhost:8000

[GATEWAY] Connected to /dev/ttyUSB0 @ 115200 baud
[GATEWAY] Listening for packets from Gateway Bridge...
[GATEWAY] Received: NODE_A @ 17.382603, 78.488869
```

---

## Step 7: Open Dashboard

```
http://localhost:8000
```

Or from any device on same WiFi:
```
http://<RPi-IP>:8000
```

You should see the animal marker on the map, updating every 2 seconds.

---

## Troubleshooting

### "Port not found: /dev/ttyUSB0"

**Solution:**

1. Check which USB port the ESP8266 is on:
   ```bash
   ls -la /dev/ttyUSB*
   ```

2. Update `config.py` with correct port:
   ```python
   GATEWAY_USB_PORT = "/dev/ttyUSB1"  # or whatever shows up
   ```

3. Restart server

---

### "Device Not Found" Error

**Possible causes:**

1. **USB cable is charge-only** (not data cable)
   - Solution: Use a known good USB data cable

2. **ESP8266 not powered**
   - Check USB port is providing power
   - Try different USB port on RPi

3. **Wrong USB port selected**
   - Run `lsusb` to see connected devices
   - Look for "Silicon Labs CP2102" (CH340 chip)

---

### "No data showing on dashboard"

**Check in order:**

1. **Is Gateway Bridge receiving LoRa packets?**
   ```bash
   # SSH into another terminal on RPi
   screen /dev/ttyUSB0 115200
   # Watch for "[FWD] NODE_A,17.38,78.48" messages
   # Press Ctrl+A then D to exit screen
   ```

2. **Is Animal ESP8266 sending GPS?**
   - Check Serial Monitor on Animal ESP8266 (at 115200 baud)
   - Should show `[TX] NODE_A,17.38,78.48` every 2 seconds

3. **Is LoRa communication working?**
   - Both modules must be at 433 MHz
   - Both must be powered with 3.3V (not 5V!)
   - Antennas must be 180mm wire (not coiled)

---

## Advantages of This Approach

✅ No SPI complexity  
✅ ESP8266 has native LoRa library support  
✅ USB is more reliable than SPI on RPi 5  
✅ Easy to replace/upgrade modules  
✅ Can power ESP8266 and LoRa independently  
✅ Better debugging (see serial output from both ends)

---

## Files Created/Modified

| File | Change |
|------|--------|
| `firmware/gateway_esp8266.ino` | NEW - Gateway bridge firmware |
| `gateway/usb_lora_handler.py` | NEW - USB serial handler |
| `config.py` | UPDATED - Added GATEWAY_TYPE, USB port settings |
| `backend/app.py` | UPDATED - Supports USB bridge mode |

---

## Reverting to SPI Mode (if needed)

If you want to go back to direct RPi SPI mode later:

```bash
# In config.py, change:
GATEWAY_TYPE = "SPI"  # Instead of "USB_BRIDGE"

# Then:
python run.py --hardware
```

---

## Next Steps

1. ✅ Flash gateway firmware to 2nd ESP8266
2. ✅ Wire LoRa module to gateway ESP8266
3. ✅ Connect via USB to RPi
4. ✅ Update config.py
5. ✅ Install pyserial
6. ✅ Run `python run.py --hardware`
7. ✅ Open dashboard and verify data flow

**You're all set!** 🎉
