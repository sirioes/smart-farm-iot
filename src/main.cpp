#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include "config.h"

// ── Object WiFi & MQTT ────────────────
WiFiClient espClient;
PubSubClient mqtt(espClient);

#ifdef PHYSICAL_MODE
unsigned long lastSend = 0;
const long sendInterval = 15000;
#endif

// ── State Spray per Titik ─────────────
bool sprayActiveA = false;
bool sprayActiveB = false;
unsigned long sprayStartA = 0;
unsigned long sprayStartB = 0;

// ── Fungsi Baca Jarak HC-SR04 ─────────
long bacaJarak(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long durasi = pulseIn(echoPin, HIGH, 30000);
  long jarak = durasi * 0.034 / 2;
  return jarak;
}

// ── Fungsi Koneksi WiFi ───────────────
void setupWiFi() {
  Serial.print("Menghubungkan ke WiFi");
  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE, IPAddress(8,8,8,8));
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung! IP: " + WiFi.localIP().toString());
}

// ── Fungsi Koneksi HiveMQ ─────────────
void reconnectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Menghubungkan ke HiveMQ...");
    if (mqtt.connect(MQTT_CLIENT_ID)) {
      Serial.println("terhubung!");
    } else {
      Serial.print("gagal, rc=");
      Serial.print(mqtt.state());
      Serial.println(" coba lagi 3 detik...");
      delay(3000);
    }
  }
}

#ifdef PHYSICAL_MODE
// ── Fungsi Kirim Data ke ThingSpeak via HTTP ──
void kirimThingSpeak(long jarakA, bool pirA, long jarakB, bool pirB) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(TS_URL) +
                 "?api_key=" + String(TS_WRITE_KEY) +
                 "&field1=" + String(jarakA) +
                 "&field2=" + String(pirA ? 1 : 0) +
                 "&field3=" + String(jarakB) +
                 "&field4=" + String(pirB ? 1 : 0) +
                 "&field5=" + String(sprayActiveA ? 1 : 0) +
                 "&field6=" + String(sprayActiveB ? 1 : 0);

    http.begin(url);
    int httpCode = http.GET();

    if (httpCode > 0) {
      Serial.println("ThingSpeak terkirim! Response: " + String(httpCode));
    } else {
      Serial.println("ThingSpeak gagal: " + http.errorToString(httpCode));
    }
    http.end();
  }
}
#endif

// ── Fungsi Mulai Spray (non-blocking) ─
void mulaiSpray(int buzzerPin, int relayPin, const char* topicStatus, const char* topicSprayer,
                const char* label, bool &sprayActive, unsigned long &sprayStart,
                long jarak, bool pir) {
  if (!sprayActive) {
    Serial.println(String("Hama terdeteksi di ") + label + "!");
    mqtt.publish(topicStatus, "hama_terdeteksi");

    digitalWrite(buzzerPin, HIGH);
    digitalWrite(relayPin, LOW);
    mqtt.publish(topicSprayer, "on");

    sprayActive = true;
    sprayStart = millis();

    Serial.println(String("Sprayer ") + label + " ON");

#ifdef PHYSICAL_MODE
    lastSend = millis();
     if (strcmp(label, "Titik A") == 0) {
      kirimThingSpeak(jarak, pir, 0, false);
    } else {
      kirimThingSpeak(0, false, jarak, pir);
    }
#endif
  }
}

// ── Fungsi Cek & Stop Spray ───────────
void cekStopSpray(int buzzerPin, int relayPin, const char* topicStatus, const char* topicSprayer,
                  const char* label, bool &sprayActive, unsigned long &sprayStart) {
  if (sprayActive && millis() - sprayStart >= DURASI_SPRAY) {
    digitalWrite(buzzerPin, LOW);
    digitalWrite(relayPin, HIGH);
    mqtt.publish(topicSprayer, "off");
    mqtt.publish(topicStatus, "aman");

    sprayActive = false;

    Serial.println(String("Sprayer ") + label + " OFF - selesai.");
  }
}

// ── Setup ─────────────────────────────
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_A, OUTPUT);
  pinMode(ECHO_A, INPUT);
  pinMode(PIR_A, INPUT);
  pinMode(BUZZER_A, OUTPUT);
  pinMode(RELAY_A, OUTPUT);
  digitalWrite(RELAY_A, HIGH);

  pinMode(TRIG_B, OUTPUT);
  pinMode(ECHO_B, INPUT);
  pinMode(PIR_B, INPUT);
  pinMode(BUZZER_B, OUTPUT);
  pinMode(RELAY_B, OUTPUT);
  digitalWrite(RELAY_B, HIGH);

  setupWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
}

// ── Loop ──────────────────────────────
void loop() {
  if (!mqtt.connected()) reconnectMQTT();
  mqtt.loop();

  cekStopSpray(BUZZER_A, RELAY_A, TOPIC_TITIK_A_STATUS, TOPIC_TITIK_A_SPRAYER,
               "Titik A", sprayActiveA, sprayStartA);
  cekStopSpray(BUZZER_B, RELAY_B, TOPIC_TITIK_B_STATUS, TOPIC_TITIK_B_SPRAYER,
               "Titik B", sprayActiveB, sprayStartB);

  long jarakA = bacaJarak(TRIG_A, ECHO_A);
  bool pirA   = digitalRead(PIR_A);

  Serial.print("[Titik A] Jarak: ");
  Serial.print(jarakA);
  Serial.print(" cm | PIR: ");
  Serial.println(pirA ? "AKTIF" : "tidak aktif");

  if (pirA && jarakA > 0 && jarakA <= JARAK_MAX) {
    mulaiSpray(BUZZER_A, RELAY_A, TOPIC_TITIK_A_STATUS, TOPIC_TITIK_A_SPRAYER,
               "Titik A", sprayActiveA, sprayStartA, jarakA, pirA);
  }

  long jarakB = bacaJarak(TRIG_B, ECHO_B);
  bool pirB   = digitalRead(PIR_B);

  Serial.print("[Titik B] Jarak: ");
  Serial.print(jarakB);
  Serial.print(" cm | PIR: ");
  Serial.println(pirB ? "AKTIF" : "tidak aktif");

  if (pirB && jarakB > 0 && jarakB <= JARAK_MAX) {
    mulaiSpray(BUZZER_B, RELAY_B, TOPIC_TITIK_B_STATUS, TOPIC_TITIK_B_SPRAYER,
               "Titik B", sprayActiveB, sprayStartB, jarakB, pirB);
  }

#ifdef PHYSICAL_MODE
  unsigned long now = millis();
  if (now - lastSend >= sendInterval) {
    lastSend = now;
    kirimThingSpeak(jarakA, pirA, jarakB, pirB);
  }
#endif

  delay(300);
}