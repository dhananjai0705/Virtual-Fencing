/*
 * Virtual Fencing — ESP8266 Gateway Bridge DIAGNOSTIC Firmware
 * 
 * This version prints detailed SPI and LoRa diagnostics to help debug
 * why packets are not being received from Animal Node.
 * 
 * Use this to isolate: SPI bus, LoRa module, packet parsing, etc.
 */

#include <SPI.h>
#include <LoRa.h>

// ── LoRa SPI Pins (ESP8266) ──
#define LORA_SS    15     // GPIO15 (CS/NSS)
#define LORA_RST   5      // GPIO5 (RESET)
#define LORA_DIO0  4      // GPIO4 (DIO0)

// ── Gateway Identity ──
#define GATEWAY_NAME "GATEWAY_1_DIAG"

// ── Timing ──
#define SERIAL_BAUD 115200

void setup()
{
    Serial.begin(SERIAL_BAUD);
    delay(2000);  // Wait for serial monitor to connect
    
    Serial.println("\n\n========================================");
    Serial.println("[DIAG] Virtual Fencing — Gateway Bridge DIAGNOSTIC");
    Serial.println("[DIAG] Initializing SPI bus...");
    
    // Initialize SPI with verbose output
    SPI.begin();
    Serial.println("[OK] SPI bus initialized");
    Serial.print("[SPI] Clock: "); Serial.println(SPI.frequency());
    
    // Configure LoRa pins
    Serial.println("[DIAG] Configuring LoRa pins...");
    Serial.print("  - SS (NSS) = GPIO"); Serial.println(LORA_SS);
    Serial.print("  - RST = GPIO"); Serial.println(LORA_RST);
    Serial.print("  - DIO0 = GPIO"); Serial.println(LORA_DIO0);
    
    pinMode(LORA_SS, OUTPUT);
    pinMode(LORA_RST, OUTPUT);
    pinMode(LORA_DIO0, INPUT);
    
    digitalWrite(LORA_SS, HIGH);
    digitalWrite(LORA_RST, HIGH);
    
    Serial.println("[OK] GPIO pins configured");
    
    // Set LoRa pins
    LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
    Serial.println("[OK] LoRa pin mappings set");
    
    // Initialize LoRa
    Serial.println("[DIAG] Starting LoRa.begin(433E6)...");
    
    if (!LoRa.begin(433E6))
    {
        Serial.println("[ERROR] LoRa.begin() FAILED!");
        Serial.println("[ERROR] This means the SX1278 module is not responding.");
        Serial.println("[ERROR] Check: power (3.3V), wiring, antenna");
        while (1)
        {
            digitalWrite(LED_BUILTIN, HIGH);
            delay(200);
            digitalWrite(LED_BUILTIN, LOW);
            delay(200);
        }
    }
    
    Serial.println("[OK] LoRa.begin() succeeded!");
    Serial.println("[OK] " GATEWAY_NAME " Ready");
    Serial.println("[OK] LoRa @ 433 MHz");
    
    Serial.println("[DIAG] Library check: LoRa.begin() succeeded");
    Serial.println("[DIAG] Register-level version read skipped for compatibility");
    
    Serial.println("[OK] Listening for packets from animal node...");
    Serial.println("========================================\n");
    
    delay(1000);
}

unsigned long lastPacket = 0;
unsigned long packetCount = 0;

void loop()
{
    // ── RECEIVE from LoRa (Animal Node) ──
    int packetSize = LoRa.parsePacket();
    
    if (packetSize)
    {
        packetCount++;
        lastPacket = millis();
        
        Serial.print("[LoRa RX] Packet size: ");
        Serial.print(packetSize);
        Serial.print(" bytes | RSSI: ");
        Serial.print(LoRa.packetRssi());
        Serial.print(" | SNR: ");
        Serial.println(LoRa.packetSnr());
        
        String loraMesg = LoRa.readString();
        
        Serial.print("[LoRa RX] Message: ");
        Serial.println(loraMesg);
        
        // Forward to RPi via USB Serial
        Serial.print("[FWD] ");
        Serial.println(loraMesg);
    }
    
    // ── Packet statistics every 10 seconds ──
    static unsigned long lastStats = 0;
    if (millis() - lastStats > 10000)
    {
        lastStats = millis();
        Serial.print("[STATS] Total packets received: ");
        Serial.print(packetCount);
        Serial.print(" | Last packet: ");
        if (packetCount == 0)
        {
            Serial.println("NONE");
            Serial.println("[WARNING] No packets received in 10 seconds!");
            Serial.println("[CHECK] - Is Animal ESP8266 powered and running?");
            Serial.println("[CHECK] - Are both LoRa modules on 433 MHz?");
            Serial.println("[CHECK] - Are antennas connected?");
            Serial.println("[CHECK] - Are wires correct (D8=NSS, D1=RST, D2=DIO0)?");
        }
        else
        {
            Serial.print((millis() - lastPacket) / 1000);
            Serial.println(" seconds ago");
        }
    }
    
    // ── RECEIVE from Serial (RPi) ──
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
                
                Serial.println("[LoRa TX] ALERT");
            }
        }
    }
    
    delay(10);
}
