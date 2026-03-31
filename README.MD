# 🌦 Weather Station System (ESP32 + Web Dashboard)

## 📌 Overview

This project is a **smart weather and soil monitoring system** using:

* ESP32 (data collection)
* Sensors:

  * DHT22 (Temperature & Humidity)
  * BMP280 (Pressure & Altitude)
  * Capacitive Soil Sensor (Moisture)
* MQTT (real-time data transmission)
* Vue + Vite (frontend dashboard)
* Flask (optional backend)

---

## 🧰 Tech Stack

* ESP32 (Arduino framework)
* MQTT (Mosquitto broker)
* Vue 3 + Vite
* Pinia (state management)
* Chart.js (graphs)
* Flask (API backend)

---

## ⚙️ HOW TO RUN THE PROJECT

---

## 🔌 1. RUN MQTT BROKER (Mosquitto)

```bash
"C:\Users\dejho\Downloads\mosquitto\mosquitto.exe" -c "C:\Users\dejho\Downloads\mosquitto\mosquitto.conf" -v
```

### Test subscription:

```bash
"C:\Users\dejho\Downloads\mosquitto\mosquitto_sub.exe" -h www.yanacreations.com -p 1883 -t "#" -v
```

---

## ⚡ 2. RUN ESP32 (PlatformIO)

1. Open project in VS Code
2. Connect ESP32
3. Upload code:

```bash
PlatformIO: Upload
```

4. Open Serial Monitor to verify readings

---

## 🖥 3. RUN FRONTEND (Vue + Vite)

```bash
cd frontend
npm install
npm run dev
```

Then open:

```
http://localhost:3000
```

---

## 🧠 4. OPTIONAL BACKEND (Flask)

```bash
cd backend
python -m venv env
.\env\Scripts\activate
pip install flask flask-cors pymongo paho-mqtt python-dotenv
python run.py
```

---


## 📊 FEATURES

* Real-time sensor data
* Soil moisture monitoring
* Temperature & humidity tracking
* Pressure & altitude readings
* Live MQTT updates
* Graph visualization
---

## 👨‍💻 Author

DeJhon
