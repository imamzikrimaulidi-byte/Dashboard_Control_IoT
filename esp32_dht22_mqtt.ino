/*
 * Penugasan Individu: Dashboard Node-RED untuk Kontrol Relay dan Monitoring Suhu
 * Board  : ESP32
 * Library: PubSubClient (Nick O'Leary), DHT sensor library (Adafruit) + Adafruit Unified Sensor
 *
 * Wiring:
 *   DHT22 DATA -> GPIO 4 (VCC 3.3V, GND; beri resistor pull-up 10k jika modul tanpa PCB)
 *   Relay IN   -> GPIO 26
 *   LED        -> GPIO 2 (LED bawaan board, atau LED + resistor 220 ohm ke GND)
 */
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ======== GANTI SESUAI KEBUTUHAN ========
const char* WIFI_SSID = "NAMA_WIFI";
const char* WIFI_PASS = "PASSWORD_WIFI";
const char* NIM       = "2410020027";          // harus sama dengan di flow.json
const char* MQTT_HOST = "broker.hivemq.com";
const int   MQTT_PORT = 1883;
const bool  RELAY_ACTIVE_LOW = false;        // ubah true jika modul relay aktif LOW
// ========================================

#define DHT_PIN    4
#define DHT_TYPE   DHT22
#define RELAY_PIN  26
#define LED_PIN    2
#define PWM_FREQ   5000
#define PWM_RES    8      // 8 bit -> 0..255
#define PUBLISH_INTERVAL 3000  // 3 detik

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient mqtt(espClient);

char topicSuhu[64], topicRelay[64], topicPwm[64];
unsigned long lastPublish = 0;

void pwmWrite(int duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

void setRelay(bool on) {
  digitalWrite(RELAY_PIN, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
  Serial.println(on ? "Relay ON" : "Relay OFF");
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  Serial.printf("Pesan [%s]: %s\n", topic, msg.c_str());

  if (strcmp(topic, topicRelay) == 0) {
    msg.toUpperCase();
    if (msg == "ON")       setRelay(true);
    else if (msg == "OFF") setRelay(false);
  } else if (strcmp(topic, topicPwm) == 0) {
    int duty = constrain(msg.toInt(), 0, 255);
    pwmWrite(duty);
    Serial.printf("PWM LED = %d\n", duty);
  }
}

void connectWiFi() {
  Serial.printf("Menghubungkan WiFi %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\nWiFi terhubung, IP: %s\n", WiFi.localIP().toString().c_str());
}

void connectMQTT() {
  while (!mqtt.connected()) {
    String clientId = "esp32-" + String(NIM) + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.print("Menghubungkan MQTT...");
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("berhasil");
      mqtt.subscribe(topicRelay);
      mqtt.subscribe(topicPwm);
    } else {
      Serial.printf("gagal (rc=%d), coba lagi 3 detik\n", mqtt.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PIN, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, 0);
#endif
  pwmWrite(0);

  dht.begin();

  snprintf(topicSuhu,  sizeof(topicSuhu),  "iot/%s/sensor/suhu",    NIM);
  snprintf(topicRelay, sizeof(topicRelay), "iot/%s/aktuator/relay", NIM);
  snprintf(topicPwm,   sizeof(topicPwm),   "iot/%s/aktuator/pwm",   NIM);

  connectWiFi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = now;
    float t = dht.readTemperature();
    if (isnan(t)) {
      Serial.println("Gagal membaca DHT22");
      return;
    }
    char buf[16];
    dtostrf(t, 1, 1, buf);
    mqtt.publish(topicSuhu, buf);
    Serial.printf("Suhu terkirim: %s C\n", buf);
  }
}
