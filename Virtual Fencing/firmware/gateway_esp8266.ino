/*
 * Virtual Fencing — ESP8266 Gateway Bridge Firmware (PROVEN RX + USB TX)
 * 
 * ✅ WORKS WITH: Generic ESP8266 modules, NodeMCU, Wemos D1 Mini
 * Based on TESTED working RX code by user.
 * Purpose: Receive GPS packets via LoRa from Animal Node (TX)
 *          and forward them via USB Serial to Raspberry Pi
 * 
 * Hardware: ESP8266 + SX1278 LoRa Module (ONLY)
 * 
 * Data Flow:
 * Animal Node --LoRa(433MHz)--> This ESP8266 --USB Serial(115200)--> RPi Backend
 * RPi Backend --USB Serial--> This ESP8266 --LoRa--> Animal Node (optional ALERT)
 * 
 * Arduino IDE Board Selection: "Generic ESP8266 Module" or "ESP8266" or "NodeMCU 1.0"
 */

#include <SPI.h>
#include <LoRa.h>

// ── LoRa SPI Pins (ESP8266) ──
#define LORA_SS    15   // D8 (GPIO15) - Chip Select / NSS
#define LORA_RST   5    // D1 (GPIO5)  - Reset
#define LORA_DIO0  4    // D2 (GPIO4)  - Interrupt / DIO0

// ── USB Serial (Hardware Serial) ──
#define USB_BAUD 115200

// ── Gateway Identity ──
#define GATEWAY_NAME "GATEWAY_1"

// ── Timing & Stats ──
unsigned long packetCount = 0;
unsigned long lastPacketMillis = 0;
unsigned long lastStatsMillis = 0;

void setup()
{
    // USB Serial communication (115200 baud)
    Serial.begin(USB_BAUD);
    delay(2000);  // Wait for Serial Monitor / RPi to connect

    Serial.println("\n\n======================================");
    Serial.println("[*] Virtual Fencing — Gateway Bridge");
    Serial.println("[*] Initializing LoRa module...");

    // Configure LoRa pins
    LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

    // Initialize LoRa at 433 MHz (MUST match Animal Node TX frequency)
    if (!LoRa.begin(433E6))
    {
        Serial.println("[ERROR] LoRa init failed!");
        Serial.println("[ERROR] Check: power (3.3V), wiring, antenna");
        while (1)
        {
            delay(500);
        }
    }

    Serial.println("[OK] " GATEWAY_NAME " Ready");
    Serial.println("[OK] LoRa @ 433 MHz");
    Serial.println("[OK] LoRa library initialized");
    
    Serial.println("[OK] Listening for packets from animal node...");
    Serial.println("======================================\n");
}

void loop()
{
    // ── RECEIVE from LoRa (Animal Node Transmitter) ──
    int packetSize = LoRa.parsePacket();

    if (packetSize)
    {
        packetCount++;
        lastPacketMillis = millis();

        // Read the incoming packet
        String msg = LoRa.readString();

        // Get signal strength for diagnostics
        int rssi = LoRa.packetRssi();

        // Print to Serial Monitor (for debugging on PC)
        Serial.println("[RX] ---------------------");
        Serial.print("Received: ");
        Serial.println(msg);
        Serial.print("RSSI: ");
        Serial.print(rssi);
        Serial.println(" dBm");
        Serial.println("-----------------------");

        // FORWARD to RPi via USB Serial (WITH PREFIX for parsing)
        // Format: [FWD] NODE_A,17.382603,78.488869
        Serial.print("[FWD] ");
        Serial.println(msg);
    }

    // ── Print health stats every 10 seconds ──
    // This helps detect when LoRa stops receiving
    if (millis() - lastStatsMillis >= 10000)
    {
        lastStatsMillis = millis();
        Serial.print("[STATS] RX packets=");
        Serial.print(packetCount);
        
        if (packetCount == 0)
        {
            Serial.println(" | waiting for first packet...");
        }
        else
        {
            Serial.print(" | last packet ");
            Serial.print((millis() - lastPacketMillis) / 1000);
            Serial.println("s ago");
        }
    }

    // ── RECEIVE from USB Serial (RPi) - Optional ALERT commands ──
    if (Serial.available())
    {
        String command = Serial.readStringUntil('\n');
        command.trim();

        if (command.length() > 0)
        {
            Serial.print("[Serial RX] ");
            Serial.println(command);

            // Forward ALERT or other commands to Animal Node via LoRa
            if (command == "ALERT")
            {
                LoRa.beginPacket();
                LoRa.print("ALERT");
                LoRa.endPacket();

                Serial.println("[LoRa TX] ALERT sent to animal node");
            }
        }
    }

    delay(10);  // Small delay to prevent CPU hogging
}
