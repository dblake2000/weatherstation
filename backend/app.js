const express = require('express');
const mongoose = require('mongoose');
const cors = require('cors');

const app = express();
app.use(cors());
app.use(express.json());

// 1. Database Connection (Standard for Node 18+)
mongoose.connect('mongodb://127.0.0.1:27017/weather_station')
    .then(() => console.log('✓ Connected to MongoDB'))
    .catch(err => console.error('✗ MongoDB Error:', err));

const readingSchema = new mongoose.Schema({
    temperature: Number, humidity: Number, pressure: Number,
    altitude: Number, heatIndex: Number, soilMoisture: Number,
    timestamp: { type: Date, default: Date.now }
});
const Reading = mongoose.model('Reading', readingSchema);

// 2. The POST Endpoint (The Bridge will send data here)
app.post('/api/weather', async (req, res) => {
    try {
        const newReading = new Reading(req.body);
        await newReading.save();
        console.log('💾 Logged to DB:', req.body);
        res.status(201).json({ status: 'success' });
    } catch (err) {
        res.status(400).json({ error: err.message });
    }
});

// 3. The GET Endpoint (For your dashboard)
app.get('/api/latest', async (req, res) => {
    const data = await Reading.findOne().sort({ timestamp: -1 });
    res.json(data || {});
});

app.listen(5050, '0.0.0.0', () => console.log('🌍 API running at http://localhost:3000'));