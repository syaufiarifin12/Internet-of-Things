#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// Konfigurasi WiFi (Default Wokwi)
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// Konfigurasi MQTT Broker
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// Topik MQTT sesuai NPM 2410010112
const char* topic_suhu  = "iot/2410010112/sensor/suhu";
const char* topic_relay = "iot/2410010112/aktuator/relay";
const char* topic_pwm   = "iot/2410010112/aktuator/pwm";

// Konfigurasi Pin
#define DHTPIN 15
#define DHTTYPE DHT22
#define RELAY_PIN 26
#define LED_PWM_PIN 2

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;

void setup_wifi() {
  delay(10);
  Serial.print("Menghubungkan ke WiFi ");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung!");
}

// Fungsi menerima perintah dari Node-RED
void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.print("Pesan masuk [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  // Kontrol Relay (GPIO 26)
  if (String(topic) == topic_relay) {
    if (message == "ON") {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("Status Relay: ON");
    } else if (message == "OFF") {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("Status Relay: OFF");
    }
  }

  // Kontrol Kecerahan LED via PWM (GPIO 2)
  if (String(topic) == topic_pwm) {
    int pwmValue = message.toInt();
    pwmValue = constrain(pwmValue, 0, 255);
    analogWrite(LED_PWM_PIN, pwmValue);
    Serial.print("Nilai PWM LED: ");
    Serial.println(pwmValue);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke MQTT Broker...");
    String clientId = "ESP32Client-2410010112-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung!");
      client.subscribe(topic_relay);
      client.subscribe(topic_pwm);
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PWM_PIN, OUTPUT);
  
  digitalWrite(RELAY_PIN, LOW);
  analogWrite(LED_PWM_PIN, 0);
  
  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Kirim data suhu DHT22 setiap 3 detik (3000 ms)
  unsigned long now = millis();
  if (now - lastMsg > 3000) {
    lastMsg = now;
    float suhu = dht.readTemperature();

    if (isnan(suhu)) {
      Serial.println("Gagal membaca sensor DHT22!");
      return;
    }

    char tempString[8];
    dtostrf(suhu, 1, 2, tempString);
    
    Serial.print("Publish Suhu: ");
    Serial.print(tempString);
    Serial.println(" °C");
    
    client.publish(topic_suhu, tempString);
  }
}
