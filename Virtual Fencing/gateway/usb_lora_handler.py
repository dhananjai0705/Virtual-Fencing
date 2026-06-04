"""
LoRa USB Serial Handler — communicates with Gateway Bridge ESP8266 via USB Serial.

This file is ONLY used when MODE = "HARDWARE" and GATEWAY_TYPE = "USB_BRIDGE" in config.py.

When hardware is ready:
1. Flash gateway_esp8266.ino to second ESP8266
2. Connect ESPto RPi via USB cable
3. pip install pyserial
4. Set GATEWAY_TYPE = "USB_BRIDGE" in config.py
5. Run: python run.py
"""

import asyncio
import serial

try:
    import serial
    HW_AVAILABLE = True
except ImportError:
    HW_AVAILABLE = False

from config import (
    GATEWAY_USB_PORT, GATEWAY_USB_BAUD,
)


class USBLoRaHandler:
    def __init__(self, callback):
        """
        callback: async function(node_name, lat, lon) called when a valid packet is received.
        """
        if not HW_AVAILABLE:
            raise RuntimeError(
                "Serial library not available. "
                "Install with: pip install pyserial\n"
                "Or use MODE = 'SIMULATOR' in config.py"
            )

        self.callback = callback
        self.serial_port = None
        self.running = False

    def _parse_packet(self, raw: str):
        """Parse 'NODE_A,17.387375,78.490608' format."""
        try:
            parts = raw.strip().split(",")
            if len(parts) == 3:
                node_name = parts[0]
                lat = float(parts[1])
                lon = float(parts[2])
                return node_name, lat, lon
        except (ValueError, IndexError):
            pass
        return None

    async def start(self):
        """Start listening for packets on USB serial (auto-reconnect enabled)."""
        self.running = True

        while self.running:
            try:
                self.serial_port = serial.Serial(GATEWAY_USB_PORT, GATEWAY_USB_BAUD, timeout=1)

                print(f"[GATEWAY] Connected to {GATEWAY_USB_PORT} @ {GATEWAY_USB_BAUD} baud")
                print("[GATEWAY] Listening for packets from Gateway Bridge...")

                await self.listen()
            except Exception as e:
                print(f"[ERROR] Failed to open serial port {GATEWAY_USB_PORT}: {e}")
                print("[GATEWAY] Retrying USB connection in 2 seconds...")
                await asyncio.sleep(2)
            finally:
                if self.serial_port:
                    try:
                        self.serial_port.close()
                    except Exception:
                        pass
                    self.serial_port = None

    async def listen(self):
        """Listen continuously for packets from ESP8266 Gateway."""
        while self.running:
            try:
                if self.serial_port.in_waiting:
                    line = self.serial_port.readline().decode('utf-8', errors='ignore')
                    line = line.strip()
                    
                    if not line:
                        await asyncio.sleep(0.01)
                        continue
                    
                    # Parse incoming data
                    # Gateway ESP8266 sends "[FWD] NODE_A,17.38,78.48"
                    if "[FWD]" in line:
                        message = line.split("[FWD]")[-1].strip()
                        
                        parsed = self._parse_packet(message)
                        if parsed:
                            node_name, lat, lon = parsed
                            print(f"[GATEWAY] Received: {node_name} @ {lat:.6f}, {lon:.6f}")
                            await self.callback(node_name, lat, lon)
                    
                    # Print diagnostic/status messages from Gateway
                    elif any(prefix in line for prefix in ["[OK]", "[ERROR]", "[STATS]", "[*]", "LoRa"]):
                        print(f"[GATEWAY-DEBUG] {line}")
                
                await asyncio.sleep(0.01)
            except Exception as e:
                print(f"[ERROR] Serial read error: {e}")
                # Exit listen loop so start() can reconnect if USB got disconnected.
                break

    def send_alert(self, node_name: str):
        """Send ALERT command to animal node via Gateway."""
        try:
            if self.serial_port and self.serial_port.is_open:
                self.serial_port.write(b"ALERT\n")
                print(f"[GATEWAY] Sent ALERT to {node_name}")
        except Exception as e:
            print(f"[ERROR] Failed to send ALERT: {e}")

    async def stop(self):
        """Stop listening and close serial port."""
        self.running = False
        if self.serial_port:
            self.serial_port.close()
            print("[GATEWAY] Serial port closed")
