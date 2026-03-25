import paho.mqtt.client as mqtt
from json import loads

class MqttClient:
    def __init__(self, app, config, mongo):
        self.mongo = mongo
        self.client = mqtt.Client()
        self.client.on_connect = self.on_connect
        self.client.on_message = self.on_message
        self.topic = "weather/station/data" 
        
        print(f"MQTT: Connecting to {config.MQTT_HOST}...")
        self.client.connect(config.MQTT_HOST, config.MQTT_PORT, 60)

    def on_connect(self, client, userdata, flags, rc):
        print(f"MQTT Connected with code {rc}")
        client.subscribe(self.topic)
        print(f"MQTT: Subscribed to {self.topic}")

    def on_message(self, client, userdata, msg):
        try:
            payload = msg.payload.decode("utf-8")
            data = loads(payload)
            self.mongo.addUpdate(data) 
            print(f"MQTT Received & Saved: {payload}")
        except Exception as e:
            print(f"MQTT Processing Error: {e}")

    def loop_start(self):
        self.client.loop_start()