from os import environ
from dotenv import load_dotenv

load_dotenv()

class Config:
    SECRET_KEY = environ.get("SECRET_KEY")
    DB_SERVER = environ.get("DB_SERVER", "localhost")
    DB_PORT = environ.get("DB_PORT", "27017")
    MQTT_HOST = environ.get("MQTT_HOST", "localhost")
    MQTT_PORT = int(environ.get("MQTT_PORT", 1883))
    UPLOADS_FOLDER = environ.get("UPLOADS_FOLDER", "uploads")