#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// Ganti sesuai identitas & jaringan Anda
const char* NIM = "2410020128";
const char* ssid = "Keluarga";
const char* password = "05241226";
const char* mqtt_server = "broker.hivemq.com";

// Pin sesuai instruksi tugas
#define DHTPIN 4
#define DHTTYPE DHT22
#define RELAY_PIN 26
#define LED_PWM_PIN 2

// Pengaturan PWM LED (ESP32 core v3.x)
const int PWM_FREQ = 5000;
const int PWM_RES = 8; // 8-bit: nilai 0 - 255

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

String topicSuhu;
String topicRelay;
String topicPwm;

unsigned long lastSend = 0;
const unsigned long intervalSend = 3000; // Kirim setiap 3 detik

void setupWiFi() {
  delay(10);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  message.trim();

  String incomingTopic = String(topic);

  // Kontrol Relay pada GPIO 26 ("ON" / "OFF")
  if (incomingTopic == topicRelay) {
    if (message == "ON") {
      digitalWrite(RELAY_PIN, HIGH);
    } else if (message == "OFF") {
      digitalWrite(RELAY_PIN, LOW);
    }
  }

  // Kontrol kecerahan LED PWM pada GPIO 2 (0 - 255)
  if (incomingTopic == topicPwm) {
    int duty = message.toInt();
    duty = constrain(duty, 0, 255);
    ledcWrite(LED_PWM_PIN, duty);
  }
}

void reconnectMQTT() {
  while (!client.connected()) {
    String clientId = "ESP32_" + String(NIM) + "_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      client.subscribe(topicRelay.c_str());
      client.subscribe(topicPwm.c_str());
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  ledcAttach(LED_PWM_PIN, PWM_FREQ, PWM_RES);
  ledcWrite(LED_PWM_PIN, 0);

  dht.begin();

  topicSuhu  = "iot/" + String(NIM) + "/sensor/suhu";
  topicRelay = "iot/" + String(NIM) + "/aktuator/relay";
  topicPwm   = "iot/" + String(NIM) + "/aktuator/pwm";

  setupWiFi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    setupWiFi();
  }
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastSend >= intervalSend) {
    lastSend = now;
    float suhu = dht.readTemperature();
    if (!isnan(suhu)) {
      char payloadSuhu[16];
      dtostrf(suhu, 4, 2, payloadSuhu);
      client.publish(topicSuhu.c_str(), payloadSuhu);
    }
  }
}