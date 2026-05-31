#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"

// ── Object WiFi & MQTT ────────────────
WiFiClient espClient;
PubSubClient mqtt(espClient);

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
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung! IP: " + WiFi.localIP().toString());
}

// ── Fungsi Koneksi MQTT ───────────────
void reconnectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Menghubungkan ke MQTT...");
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

// ── Fungsi Aksi Deteksi ───────────────
void aksiDeteksi(int buzzerPin, int relayPin, const char* topicStatus, const char* topicSprayer, const char* label) {
  Serial.println(String("Hama terdeteksi di ") + label + "!");
  mqtt.publish(topicStatus, "hama_terdeteksi");

  // Buzzer & sprayer ON
  digitalWrite(buzzerPin, HIGH);
  digitalWrite(relayPin, LOW);
  mqtt.publish(topicSprayer, "on");

  delay(DURASI_SPRAY);

  // Buzzer & sprayer OFF
  digitalWrite(buzzerPin, LOW);
  digitalWrite(relayPin, HIGH);
  mqtt.publish(topicSprayer, "off");
  mqtt.publish(topicStatus, "aman");

  Serial.println(String("Spray ") + label + " selesai.");
}

// ── Setup ─────────────────────────────
void setup() {
  Serial.begin(115200);

  // Pin Titik A
  pinMode(TRIG_A, OUTPUT);
  pinMode(ECHO_A, INPUT);
  pinMode(PIR_A, INPUT);
  pinMode(BUZZER_A, OUTPUT);
  pinMode(RELAY_A, OUTPUT);
  digitalWrite(RELAY_A, HIGH);

  // Pin Titik B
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

  // ── Baca Sensor Titik A ──────────────
  long jarakA = bacaJarak(TRIG_A, ECHO_A);
  bool pirA   = digitalRead(PIR_A);

  Serial.print("[Titik A] Jarak: ");
  Serial.print(jarakA);
  Serial.print(" cm | PIR: ");
  Serial.println(pirA ? "AKTIF" : "tidak aktif");

  if (pirA && jarakA > 0 && jarakA <= JARAK_MAX) {
    aksiDeteksi(BUZZER_A, RELAY_A, TOPIC_TITIK_A_STATUS, TOPIC_TITIK_A_SPRAYER, "Titik A");
  }

  // ── Baca Sensor Titik B ──────────────
  long jarakB = bacaJarak(TRIG_B, ECHO_B);
  bool pirB   = digitalRead(PIR_B);

  Serial.print("[Titik B] Jarak: ");
  Serial.print(jarakB);
  Serial.print(" cm | PIR: ");
  Serial.println(pirB ? "AKTIF" : "tidak aktif");

  if (pirB && jarakB > 0 && jarakB <= JARAK_MAX) {
    aksiDeteksi(BUZZER_B, RELAY_B, TOPIC_TITIK_B_STATUS, TOPIC_TITIK_B_SPRAYER, "Titik B");
  }

  delay(300);
}