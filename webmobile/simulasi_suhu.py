import random
import time
import paho.mqtt.client as mqtt

NIM = "2410020128"
MQTT_BROKER = "broker.hivemq.com"
MQTT_PORT = 1883
TOPIC_SUHU = f"iot/2410020128/sensor/suhu"
INTERVAL_DETIK = 3  # kirim otomatis tiap 3 detik


def baca_suhu_simulasi():
    # Simulasi suhu ruang/DHT22 sekitar 26.0 - 30.0 °C
    return round(random.uniform(26.0, 30.0), 2)


def buat_client():
    try:
        return mqtt.Client(mqtt.CallbackAPIVersion.VERSION1, protocol=mqtt.MQTTv311)
    except AttributeError:
        return mqtt.Client(protocol=mqtt.MQTTv311)


def main():
    client = buat_client()
    client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
    client.loop_start()
    print(f"Terhubung ke {MQTT_BROKER}:{MQTT_PORT}. Mengirim ke {TOPIC_SUHU}...")

    try:
        while True:
            suhu = baca_suhu_simulasi()
            client.publish(TOPIC_SUHU, str(suhu), qos=0)
            print(f"Terkirim otomatis: {TOPIC_SUHU} -> {suhu} °C")
            time.sleep(INTERVAL_DETIK)
    except KeyboardInterrupt:
        print("\nDihentikan.")
    finally:
        client.loop_stop()
        client.disconnect()


if __name__ == "__main__":
    main()