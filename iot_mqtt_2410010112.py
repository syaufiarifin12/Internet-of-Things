# Nama : Syaufi Arifin Mardhotillah
# NPM  : 2410010112
# Tugas: Proyek Mini IoT - Simulasi Perangkat ESP32 (MQTT Client)

import time
import random
import paho.mqtt.client as mqtt

MQTT_BROKER = "broker.hivemq.com"
MQTT_PORT = 1883

TOPIC_SUHU = "iot/2410010112/sensor/suhu"
TOPIC_RELAY = "iot/2410010112/aktuator/relay"
TOPIC_PWM = "iot/2410010112/aktuator/pwm"

relay_status = "OFF"
pwm_value = 0

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("[INFO] Terhubung ke MQTT Broker!")
        client.subscribe(TOPIC_RELAY)
        client.subscribe(TOPIC_PWM)
        print(f"[INFO] Subscribe ke topik: {TOPIC_RELAY} & {TOPIC_PWM}")
    else:
        print(f"[ERROR] Gagal terhubung, kode: {rc}")

def on_message(client, userdata, msg):
    global relay_status, pwm_value
    topic = msg.topic
    payload = msg.payload.decode("utf-8").strip()
    print(f"\n[PERINTAH MASUK] Topik: {topic} | Payload: {payload}")

    if topic == TOPIC_RELAY:
        if payload in ["ON", "OFF"]:
            relay_status = payload
            print(f" -> Status Relay (GPIO 26): {relay_status}")
    elif topic == TOPIC_PWM:
        try:
            val = int(float(payload))
            pwm_value = max(0, min(255, val))
            print(f" -> Nilai PWM LED (GPIO 2): {pwm_value}/255")
        except ValueError:
            print(" -> [WARNING] Nilai PWM tidak valid")

def main():
    client_id = f"PythonClient-2410010112-{random.randint(1000, 9999)}"
    client = mqtt.Client(client_id=client_id)
    client.on_connect = on_connect
    client.on_message = on_message

    print(f"Menghubungkan ke {MQTT_BROKER}...")
    client.connect(MQTT_BROKER, MQTT_PORT, 60)
    client.loop_start()

    try:
        while True:
            suhu = round(random.uniform(26.0, 33.0), 2)
            client.publish(TOPIC_SUHU, str(suhu))
            print(f"[PUBLISH] Suhu DHT22: {suhu} °C -> {TOPIC_SUHU} | Relay: {relay_status} | PWM: {pwm_value}")
            time.sleep(3)
    except KeyboardInterrupt:
        print("\n[INFO] Program dihentikan.")
        client.loop_stop()
        client.disconnect()

if __name__ == "__main__":
    main()
