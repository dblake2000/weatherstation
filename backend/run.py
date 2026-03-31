from app import app, Mqtt

if __name__ == "__main__":
    # Start MQTT loop before Flask
    Mqtt.loop_start()
    
    
    #app.run(host='0.0.0.0', port=5000, debug=True)
    app.run(host='0.0.0.0', port=5000, debug=True, use_reloader=False)