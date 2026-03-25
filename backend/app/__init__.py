from flask import Flask
from flask_cors import CORS
from .config import Config
from .functions import DB
from .mqtt import MqttClient

app = Flask(__name__)
CORS(app)
app.config.from_object(Config)

mongo = DB(Config)
Mqtt = MqttClient(app, Config, mongo)

from app import routes