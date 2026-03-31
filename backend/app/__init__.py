import os
from flask import Flask
from flask_cors import CORS
from .config import Config
from .functions import DB
from .mqtt import MqttClient


#static_folder_path = os.path.join(os.path.dirname(__file__), '..', '..', 'frontend', 'static')

app = Flask(__name__)
CORS(app)
app.config.from_object(Config)

mongo = DB(Config)
Mqtt = MqttClient(app, Config, mongo)

from app import routes