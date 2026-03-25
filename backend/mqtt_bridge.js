const mqtt = require('mqtt');
const axios = require('axios');
require('dotenv').config();

// Connect to the broker using your .env file
const client = mqtt.connect(process.env.MQTT_BROKER || 'mqtt://localhost');

client.on('connect', () => {
    console.log('✓ Bridge connected to Mosquitto');
    client.subscribe('weather/station/data'); // Topic MUST match ESP32
});

client.on('message', async (topic, message) => {
    try {
        const payload = JSON.parse(message.toString());
        // Forward to your Node.js API (Port 3000 from your .env)
        const response = await axios.post(`http://localhost:${process.env.PORT || 3000}/api/weather`, payload);
        console.log(`🚀 Bridge -> API Success: ${response.status}`);
    } catch (err) {
        console.log('✗ Bridge Error:', err.message);
    }
});