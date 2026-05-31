#pragma once

// ── Mode: uncomment salah satu ────────
// #define WOKWI_MODE     // pakai ini untuk simulator Wokwi
#define PHYSICAL_MODE  // pakai ini untuk ESP32 fisik

// ── WiFi ──────────────────────────────
#ifdef WOKWI_MODE
  #define WIFI_SSID     "Wokwi-GUEST"
  #define WIFI_PASSWORD ""
#else
  #define WIFI_SSID     "Nidiooxx"
  #define WIFI_PASSWORD "Hermanos"
#endif

// ── HiveMQ MQTT ───────────────────────
#define MQTT_BROKER    "broker.hivemq.com"
#define MQTT_PORT      1883
#define MQTT_CLIENT_ID "esp32-smartfarm-01"

// ── Topic MQTT ────────────────────────
#define TOPIC_TITIK_A_STATUS   "sawah/titikA/status"
#define TOPIC_TITIK_A_SPRAYER  "sawah/titikA/sprayer"
#define TOPIC_TITIK_B_STATUS   "sawah/titikB/status"
#define TOPIC_TITIK_B_SPRAYER  "sawah/titikB/sprayer"

// ── Pin Titik A ───────────────────────
#define TRIG_A    5
#define ECHO_A    18
#define PIR_A     19
#define BUZZER_A  21
#define RELAY_A   22

// ── Pin Titik B ───────────────────────
#define TRIG_B    23
#define ECHO_B    25
#define PIR_B     26
#define BUZZER_B  27
#define RELAY_B   32

// ── Threshold ─────────────────────────
#define JARAK_MAX     20
#define DURASI_SPRAY  5000

// ── ThingSpeak HTTP (hanya untuk fisik) ──
#ifdef PHYSICAL_MODE
  #define TS_WRITE_KEY  "53JM1HG1B3JF23TB"
  #define TS_URL        "http://api.thingspeak.com/update"
#endif