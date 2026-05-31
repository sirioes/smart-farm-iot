# 🌾 Smart Farming IoT — Deteksi & Pengusir Hama Tikus

Sistem otomatis berbasis ESP32 dengan MQTT untuk mendeteksi
dan mengusir hama tikus di sawah padi.

## Hardware
- 1x ESP32
- 2x HC-SR04 (Ultrasonik)
- 2x PIR Sensor
- 2x Buzzer
- 2x Relay Module
- 2x Mini Pump/Sprayer

## Platform
- PlatformIO + Arduino Framework
- MQTT Broker: HiveMQ (broker.hivemq.com)

## Struktur Sistem
- Titik A = Depan Sawah
- Titik B = Belakang Sawah
- Setiap titik bekerja independen