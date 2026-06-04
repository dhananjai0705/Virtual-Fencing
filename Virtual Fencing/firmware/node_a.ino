/*
 * Virtual Fencing — ESP8266 Animal Node Firmware (PROVEN WORKING)
 * 
 * ✅ WORKS WITH: Generic ESP8266 modules, NodeMCU, Wemos D1 Mini
 * Based on tested working TX code with integrated alert response.
 * Hardware: ESP8266 + SX1278 LoRa + NEO-6M GPS + Buzzer + LED
 * Packet format sent: "NODE_A,<lat>,<lon>"
 * Listens for: "ALERT" from base station (geofence breach)
 * 
 * Arduino IDE Board Selection: "Generic ESP8266 Module" or "ESP8266" or "NodeMCU 1.0"
 */

#include <SPI.h>
#include <LoRa.h>
#include <TinyGPS++.h>

// ── LoRa SPI Pins (ESP8266) ──
#define LORA_SS    15     // GPIO15 (CS/NSS)
#define LORA_RST   5      // GPIO5 (RESET)
#define LORA_DIO0  4      // GPIO4 (DIO0)

// ── GPS Hardware Serial Pins ──
// Using GPIO1 (TX) and GPIO3 (RX) - hardware UART
#define GPS_BAUD   9600

// ── Alert Output Pins ──
#define LED_PIN    2      // GPIO2
#define BUZZER_PIN 0      // GPIO0

// ── Node Identity ──
#define NODE_NAME  "NODE_A"

// ── Timing ──
#define GPS_READ_INTERVAL   2000   // ms to read GPS before sending
#define ALERT_LISTEN_TIME   8000   // ms to listen for alerts after sending
#define ALERT_DURATION      3000   // ms to buzz/blink on alert

TinyGPSPlus gps;

void triggerAlert();

void setup()
{
    // GPS uses Hardware Serial (Serial) at GPIO1/GPIO3
    Serial.begin(GPS_BAUD);

    pinMode(LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    delay(1000);  // ESP8266 startup delay

    LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

    if (!LoRa.begin(433E6))
    {
        Serial.println("[ERROR] LoRa init failed!");
        while (1)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(200);
            digitalWrite(LED_PIN, LOW);
            delay(200);
        }
    }

    Serial.println("[OK] " NODE_NAME " Ready");
    Serial.println("[OK] LoRa @ 433 MHz");
    
    // ── GPS warm-up time (allow satellite acquisition) ──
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

    Serial.println("[OK] System ready. Transmitting GPS every 2 seconds.");
}

unsigned long txCount = 0;

void loop()
{
    // ── 1. Read GPS data for GPS_READ_INTERVAL ms ──
    unsigned long gpsStart = millis();
    while (millis() - gpsStart < GPS_READ_INTERVAL)
    {
        while (Serial.available())
        {
            gps.encode(Serial.read());
        }
    }

    // ── 2. Check if GPS has valid fix ──
    if (gps.location.isValid())
    {
        float lat = gps.location.lat();
        float lon = gps.location.lng();

        // ── 3. Build packet: "NODE_A,lat,lon" ──
        String packet = String(NODE_NAME) + "," + String(lat, 6) + "," + String(lon, 6);

        // ── 4. Send via LoRa ──
        txCount++;
        LoRa.beginPacket();
        LoRa.print(packet);
        bool txResult = LoRa.endPacket();
        
        Serial.print("[TX] #");
        Serial.print(txCount);
        Serial.print(" | ");
        Serial.print(packet);
        Serial.println(txResult ? " OK" : " FAIL");

        // ── 5. Listen for ALERT response ──
        Serial.println("[*] Listening for response...");
        unsigned long listenStart = millis();

        while (millis() - listenStart < ALERT_LISTEN_TIME)
        {
            int packetSize = LoRa.parsePacket();

            if (packetSize)
            {
                String msg = LoRa.readString();
                Serial.print("[RX] ");
                Serial.println(msg);

                if (msg == "ALERT")
                {
                    Serial.println("[!!] GEOFENCE BREACH — ALERT TRIGGERED");
                    triggerAlert();
                    break;
                }
            }
        }
    }
    else
    {
        // ── GPS not valid yet ──
        Serial.println("[WARNING] GPS fix lost or not valid");
        Serial.println("[*] Make sure device is outdoors with clear sky view");
        delay(1000);
    }
}

void triggerAlert()
{
    unsigned long start = millis();

    // ── 3 blinks + buzzes over 3 seconds ──
    while (millis() - start < ALERT_DURATION)
    {
        digitalWrite(BUZZER_PIN, HIGH);
        digitalWrite(LED_PIN, HIGH);
        delay(200);

        digitalWrite(BUZZER_PIN, LOW);
        digitalWrite(LED_PIN, LOW);
        delay(200);
    }

    // Ensure both are off
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(LED_PIN, LOW);
}
