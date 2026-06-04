# ESP8266 Virtual Fencing Node — Hardware Wiring Guide

## Overview
**Microcontroller:** ESP8266 (NodeMCU v2.0)  
**Main Components:**
- SX1278 LoRa Module (433 MHz)
- NEO-6M GPS Module
- Buzzer (5V active/passive)
- LED (5mm, any color)
- Resistors & Capacitors (optional, for stability)

---

## Important: Pin Conflict Resolution

**Original Issue**: D6 (GPIO12) cannot be used for both LoRa **MISO** and GPS **TX** simultaneously.

**Solution**: GPIO12 is a **fixed hardware SPI pin** and must be MISO for the LoRa module. Therefore:
- GPS uses **GPIO1 (TX) and GPIO3 (RX)** — the hardware UART pins
- This means **Serial debug output is disabled** while GPS is active (they share the same pins)
- This is a standard tradeoff in embedded GPS projects where GPIO availability is limited

---

## Pin Mapping Reference

### ESP8266 NodeMCU Board Pinout

| NodeMCU Pin | GPIO # | Arduino Name | Function |
|-------------|--------|--------------|----------|
| D0          | GPIO16 | D0           | (avoid — RTC) |
| D1          | GPIO5  | D1           | **LoRa RESET** |
| D2          | GPIO4  | D2           | **LoRa DIO0** |
| D3          | GPIO0  | D3           | **Buzzer** |
| D4          | GPIO2  | D4           | **LED** |
| D5          | GPIO14 | D5           | SPI CLK (LoRa) |
| D6          | GPIO12 | D6           | SPI MISO (LoRa) |
| D7          | GPIO13 | D7           | SPI MOSI (LoRa) |
| D8          | GPIO15 | D8           | **LoRa CS/NSS** |
| TX          | GPIO1  | TX           | **GPS TX** |
| RX          | GPIO3  | RX           | **GPS RX** |
| GND         | —      | GND          | Ground |
| 3V3         | —      | 3V3          | 3.3V Power |
| 5V          | —      | 5V           | 5V USB Power |

---

## Detailed Component Connections

### 1. **SX1278 LoRa Module → ESP8266**

| SX1278 Pin | ESP8266 Pin | GPIO    | Notes |
|-----------|------------|---------|-------|
| VCC       | 3V3        | 3V3     | 3.3V power (add 10µF capacitor to GND) |
| GND       | GND        | GND     | Ground plane |
| MISO      | D6         | GPIO12  | Hardware SPI |
| MOSI      | D7         | GPIO13  | Hardware SPI |
| SCK       | CLK        | GPIO14  | Hardware SPI (shared with D5) |
| NSS       | D8         | GPIO15  | **Chip Select** |
| RESET     | D1         | GPIO5   | **RESET pin** |
| DIO0      | D2         | GPIO4   | **TX/RX Done** |

#### Capacitor Addition (Important for stability):
- **10µF electrolytic capacitor** between VCC and GND on LoRa module

---

### 2. **NEO-6M GPS Module → ESP8266**

| GPS Module Pin | ESP8266 Pin | GPIO    | Notes |
|----------------|------------|---------|-------|
| VCC            | 5V         | 5V      | 5V power (GPS draws ~30mA) |
| GND            | GND        | GND     | Ground |
| RX             | TX         | GPIO1   | **Hardware Serial TX pin** |
| TX             | RX         | GPIO3   | **Hardware Serial RX pin** |

#### Important:
- GPS uses **9600 baud** HardwareSerial (built-in UART, not SoftwareSerial)
- GPIO1 (TX) and GPIO3 (RX) are the only available pins without SPI conflicts
- **Note**: This disables the debug Serial monitor (Serial output shares same pins)
- Requires 5V power (can also use 3V3 with voltage regulator)
- Add **10µF capacitor** between VCC and GND for stability

---

### 3. **Buzzer → ESP8266**

| Buzzer Pin | ESP8266 Pin | GPIO  | Notes |
|-----------|------------|-------|-------|
| Positive  | D3         | GPIO0 | 5V or 3V3 (check buzzer specs) |
| Negative  | GND        | GND   | Ground |

#### Options:
- **Active Buzzer** (5V recommended): Simple ON/OFF control
- **Passive Buzzer**: Needs PWM for sound (frequency-dependent)

---

### 4. **LED → ESP8266**

| LED Pin | ESP8266 Pin | GPIO  | Notes |
|---------|------------|-------|-------|
| Anode   | D4 + 220Ω  | GPIO2 | Through 220Ω resistor |
| Cathode | GND        | GND   | Ground |

#### Resistor Calculation:
- For 3.3V GPIO: **220Ω resistor** (safe for all LED colors)
- Formula: R = (V_gpio - V_led) / I = (3.3V - 2.0V) / 10mA ≈ 130Ω (use 220Ω for safety)

---

## Complete Wiring Summary Table

```
┌─────────────────────────────────────────────────────────┐
│         ESP8266 NodeMCU v2.0 — Front View             │
├─────────────────────────────────────────────────────────┤
│ A0   GND  D0  D1  D2  D3  D4  D5  D6  D7  D8  D9       │
│ 3V3  VIN  VIN  GND VIN  VIN  VIN  VIN  VIN  GND  GND   │
├─────────────────────────────────────────────────────────┤
└─────────────────────────────────────────────────────────┘

CONNECTIONS:
┌──────────────┬──────────────┬────────────┐
│ Component    │ ESP8266 Pin  │ GPIO #     │
├──────────────┼──────────────┼────────────┤
│ LoRa DIO0    │ D2           │ GPIO4      │
│ LoRa Reset   │ D1           │ GPIO5      │
│ LoRa NSS     │ D8           │ GPIO15     │
│ LoRa MOSI    │ D7           │ GPIO13     │
│ LoRa MISO    │ D6           │ GPIO12     │
│ LoRa SCK     │ CLK (D5)     │ GPIO14     │
│              │              │            │
│ GPS TX       │ TX           │ GPIO1      │
│ GPS RX       │ RX           │ GPIO3      │
│              │              │            │
│ LED          │ D4 + 220Ω    │ GPIO2      │
│ Buzzer       │ D3           │ GPIO0      │
└──────────────┴──────────────┴────────────┘
```

---

## Power Considerations

### ESP8266 Power Budget
| Component | Current | Voltage | Notes |
|-----------|---------|---------|-------|
| ESP8266   | ~80 mA  | 3.3V    | Peak during TX |
| LoRa TX   | ~100 mA | 3.3V    | Peak during LoRa transmission |
| GPS Module| ~30 mA  | 5V      | Continuous |
| LED       | ~10 mA  | 3.3V    | When active |
| Buzzer    | ~20 mA  | 5V      | When active |
| **Total** | **~240 mA** | Mixed | **Peak current** |

### Recommended Power Supply:
- **USB Power**: 1A @ 5V (via microUSB on NodeMCU)
- **Battery**: 5V powerbank / 4x AA batteries (6V) with LDO regulator

---

## Firmware Requirements & Arduino IDE Setup

### Step 1: Install Arduino IDE
1. Download from: https://www.arduino.cc/en/software
2. Install and launch Arduino IDE

### Step 2: Add ESP8266 Board Support

1. Open Arduino IDE
2. Go to **File** → **Preferences**
3. In the **Additional Board Manager URLs** field, paste this URL:
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
4. Click **OK**
5. Go to **Tools** → **Board** → **Board Manager**
6. Search for `ESP8266`
7. Click the result by **ESP8266 Community**
8. Click **Install** (wait ~2 minutes for download)
9. Once installed, close Board Manager

### Step 3: Install Required Libraries

1. Go to **Sketch** → **Include Library** → **Manage Libraries**
2. A Library Manager window opens
3. Install each library below (search by name, click Install):

#### Library 1: LoRa (for SX1278 module)
- **Search for:** `LoRa`
- **Author:** Sandeep Mistry
- **Click:** Install

#### Library 2: TinyGPS++ (for NEO-6M GPS module)
- **Search for:** `TinyGPS++`
- **Author:** Mikal Hart
- **Click:** Install

#### Library 3: SPI (built-in, but verify)
- **Search for:** `SPI`
- Usually pre-installed with ESP8266 core

**Note:** SoftwareSerial is NOT needed (using hardware Serial/UART instead)

### Step 4: Select Board & Port

1. Go to **Tools** → **Board** → **ESP8266 Boards**
2. Select: **NodeMCU 1.0 (ESP-12E Module)**
3. Go to **Tools** → **Port**
4. Select your **COM#** port (where ESP8266 is connected via USB)
5. Go to **Tools** → **Upload Speed** → **115200** (standard for ESP8266)

### Step 5: Upload Code

1. Open `firmware/node_a.ino` in Arduino IDE
2. Click the **Upload button** (→ arrow icon)
3. Wait for upload to complete (should show "Done uploading")

### Step 6: Verify Installation

1. After upload completes, open **Tools** → **Serial Monitor**
2. Set baud rate to **115200** (bottom-right corner)
3. Watch for messages:
   - `[OK] NODE_A Ready` ✅
   - `[OK] LoRa @ 433 MHz` ✅
   - If you see these, ALL libraries are correctly installed!

### ESP8266 Libraries Summary

| Library | Author | Version | Purpose | Install Method |
|---------|--------|---------|---------|-----------------|
| **ESP8266 Core** | ESP8266 Community | 3.x+ | Microcontroller support | Board Manager |
| **LoRa** | Sandeep Mistry | 0.8.0+ | SX1278 communication | Library Manager |
| **TinyGPS++** | Mikal Hart | 1.0.3+ | GPS NMEA parsing | Library Manager |
| **SPI** | Arduino | Built-in | SPI bus protocol | Built-in (verify) |

### Serial Monitor Output — What to Expect

```
[OK] NODE_A Ready
[OK] LoRa @ 433 MHz
[TX] NODE_A,17.387375,78.490608
[RX] ALERT
[!!] GEOFENCE BREACH — ALERT TRIGGERED
```

---

## Common Installation Issues

| Error | Cause | Solution |
|-------|-------|----------|
| `Board "NodeMCU 1.0" not found` | ESP8266 board not installed | Go to Board Manager, search ESP8266, install ESP8266 Community |
| `fatal error: LoRa.h: No such file` | LoRa library missing | Go to Library Manager, search "LoRa", install Sandeep Mistry version |
| `fatal error: TinyGPS++.h: No such file` | TinyGPS++ library missing | Go to Library Manager, search "TinyGPS++", install Mikal Hart version |
| Upload fails / port not showing | USB driver missing | Install CH340 driver: https://www.wch.cn/products/CH341SER.html |
| Serial Monitor shows garbage text | Wrong baud rate | Change Serial Monitor to **115200 baud** |
| No output in Serial Monitor | ESP8266 not executing | Check USB cable, press RST button on ESP8266 board |

---

## Serial Monitor Settings

**Baud Rate:** 115200 (ESP8266 debug output)  
**Line Ending:** Both NL & CR (or None)  
**Hardware Serial:** GPIO1 (TX) & GPIO3 (RX) — used by GPS module

---

---

## Troubleshooting

| Issue | Cause | Fix |
|-------|-------|-----|
| LoRa not initializing | Wrong pins / no power | Check DVCC, add 10µF cap, verify pins |
| GPS no fix | GPS needs warm-up | Wait 30-60s, add capacitor |
| Buzzer doesn't beep | Wrong polarity / GPIO0 conflict | Check positive/negative, use D3 only |
| LED stays ON | Resistor too small | Use 220Ω minimum |
| Random crashes | Power instability | Add bulk capacitor (100µF) to 5V rail |

---

## Testing Checklist

- [ ] ESP8266 boots (debug output on Serial Monitor @ 115200)
- [ ] LoRa module detects and prints "[OK] LoRa @ 433 MHz"
- [ ] GPS gets fix (watch latitude/longitude change)
- [ ] Buzzer beeps 3x on startup (optional test)
- [ ] LED blinks on LoRa TX
- [ ] Receives "ALERT" command and triggers buzzer+LED

---

## Files Modified
- `firmware/node_a.ino` — Updated for ESP8266 (SoftwareSerial, GPIO pin mapping)
- `ESP8266_WIRING_GUIDE.md` — This file (new)

---

## Additional Resources
- [ESP8266 Pinout Reference](https://randomnerdtutorials.com/esp8266-pinout-reference/)
- [SX1278 LoRa Datasheet](https://www.semtech.com/uploads/documents/DS_SX1276-7-8-9_W_APP_V5.pdf)
- [NEO-6M GPS Datasheet](https://www.u-blox.com/sites/default/files/products/documents/NEO-6_DataSheet_%28GPS.G6-HW-09005%29.pdf)
