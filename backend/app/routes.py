from flask import jsonify, request
from . import app, mongo  # Use relative import
import os

@app.route('/api/climo/get/<start>/<end>', methods=['GET'])
def get_weather_data(start, end):
    try:
        data = mongo.getAllInRange(start, end)
        if data:
            return jsonify({"status": "found", "data": data})
        return jsonify({"status": "not found", "data": []}), 404
    except Exception as e:
        return jsonify({"status": "error", "message": str(e)}), 500
    
#@app.route('/')
#def index():
       # return app.send_static_file('index.html')