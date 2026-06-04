/*
 * Virtual Fencing — ESP8266 Animal Node DIAGNOSTIC Firmware
 * 
 * This version prints detailed SPI and LoRa diagnostics to help debug
 * why packets are not being received by Gateway.
 * 
 * Use this to verify GPS is working, LoRa TX is working, etc.
 */

#include <SPI.h>
#include <LoRa.h>
#include <TinyGPS++.h>

// ── LoRa SPI Pins (ESP8266) ──
#define LORA_SS    15     // GPIO15 (CS/NSS)
#define LORA_RST   5      // GPIO5 (RESET)
#define LORA_DIO0  4      // GPIO4 (DIO0)

// ── GPS Hardware Serial Pins ──
#define GPS_BAUD   9600

// ── Alert Output Pins ──
#define LED_PIN    2      // GPIO2
#define BUZZER_PIN 0      // GPIO0

// ── Node Identity ──
#define NODE_NAME  "NODE_A"

// ── Timing ──
#define GPS_SEND_INTERVAL 2000

TinyGPSPlus gps;

void setup()
{
    Serial.begin(GPS_BAUD);
    delay(2000);  // Wait for serial monitor
    
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    Serial.println("\n\n========================================");
    Serial.println("[DIAG] Virtual Fencing — Animal Node DIAGNOSTIC");
    Serial.println("[DIAG] Initializing SPI bus...");
    
    // Initialize SPI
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
            digitalWrite(LED_PIN, HIGH);
            delay(200);
            digitalWrite(LED_PIN, LOW);
            delay(200);
        }
    }
    
    Serial.println("[OK] LoRa.begin() succeeded!");
    Serial.println("[OK] " NODE_NAME " Ready");
    Serial.println("[OK] LoRa @ 433 MHz");
    
    Serial.println("[DIAG] Library check: LoRa.begin() succeeded");
    Serial.println("[DIAG] Register-level version read skipped for compatibility");
    
    Serial.println("[*] Waiting for GPS fix... (60 seconds)");
    for (int i = 0; i < 60; i++)
    {
        while (Serial.available())
        {
            gps.encode(Serial.read());
        }
        if (gps.location.isValid())
        {
            Serial.println("[OK] GPS locked!");
            break;
        }
        digitalWrite(LED_PIN, HIGH);
        delay(500);
        digitalWrite(LED_PIN, LOW);
        delay(500);
    }
    
    Serial.println("========================================\n");
    Serial.println("[OK] Ready to transmit GPS data");
}

unsigned long txCount = 0;
unsigned long lastTX = 0;

void loop()
{
    // ── 1. Read GPS data ──
    unsigned long gpsStart = millis();
    while (millis() - gpsStart < GPS_SEND_INTERVAL)
    {
        while (Serial.available())
        {
            gps.encode(Serial.read());
        }
    }

    float lat = gps.location.lat();
    float lon = gps.location.lng();

    // ── 2. Send packet: "NODE_A,lat,lon" ──
    String packet = String(NODE_NAME) + "," + String(lat, 6) + "," + String(lon, 6);

    txCount++;
    lastTX = millis();
    
    Serial.print("[TX] Attempt #");
    Serial.print(txCount);
    Serial.print(" | Packet: ");
    Serial.println(packet);

    // Attempt transmission
    LoRa.beginPacket();
    LoRa.print(packet);
    bool txOK = LoRa.endPacket();
    
    if (txOK)
    {
        Serial.println("[OK] Packet sent successfully!");
    }
    else
    {
        Serial.println("[ERROR] Packet transmission failed!");
    }

    // GPS validation
    if (!gps.location.isValid())
    {
        Serial.println("[WARNING] GPS fix lost! Make sure outdoors with sky view.");
    }
    
    // ── 3. Listen for ALERT response ──
    Serial.println("[*] Listening for ALERT response...");
    unsigned long listenStart = millis();

    while (millis() - listenStart < 8000)
    {
        int packetSize = LoRa.parsePacket();

        if (packetSize)
        {
            String msg = LoRa.readString();
            Serial.print("[RX] ALERT received! Message: ");
            Serial.println(msg);

            if (msg == "ALERT")
            {
                Serial.println("[!!] GEOFENCE BREACH — ALERT TRIGGERED");
                // Trigger buzzer/LED (simplified for diagnostics)
                for (int i = 0; i < 3; i++)
                {
                    digitalWrite(BUZZER_PIN, HIGH);
                    digitalWrite(LED_PIN, HIGH);
                    delay(200);
                    digitalWrite(BUZZER_PIN, LOW);
                    digitalWrite(LED_PIN, LOW);
                    delay(200);
                }
                break;
            }
        }
    }
    
    Serial.println();  // Blank line for readability
}
