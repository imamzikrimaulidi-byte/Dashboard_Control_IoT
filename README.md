# Dashboard Node-RED untuk Kontrol Relay dan Monitoring Suhu

Isi: `flow.json` (Node-RED), `esp32_dht22_mqtt.ino` (ESP32).

## Langkah menjalankan
1. **Ganti NIM**: cari `NIM_ANDA` di `flow.json` dan `esp32_dht22_mqtt.ino`, ganti dengan NIM Anda (Find & Replace).
2. **ESP32**: isi `WIFI_SSID` dan `WIFI_PASS`. Install library via Library Manager: *PubSubClient*, *DHT sensor library*, *Adafruit Unified Sensor*. Upload ke ESP32.
3. **Node-RED**: install `node-red-dashboard` (Manage palette), lalu menu > Import > pilih `flow.json` > Deploy.
4. Buka dashboard di `http://localhost:1880/ui`.

## Wiring
DHT22 -> GPIO 4, Relay -> GPIO 26, LED -> GPIO 2.

## Topik MQTT (broker.hivemq.com:1883)
- `iot/[NIM]/sensor/suhu`    (ESP32 -> Node-RED, tiap 3 detik)
- `iot/[NIM]/aktuator/relay` ("ON"/"OFF")
- `iot/[NIM]/aktuator/pwm`   (0-255)

## Upload ke GitHub
git init && git add . && git commit -m "Tugas IoT" 
lalu buat repo di GitHub, `git remote add origin <url>`, `git push -u origin main`, kirim link repo ke Classroom.
