<template>
  <div class="advisory-root">
    <div class="advisory-content">
      <!-- PAGE HEADER -->
      <div class="page-header">
        <div>
          <h1 class="page-title">Environmental <span class="accent">Advisory</span></h1>
          <p class="page-subtitle">Live Kingston weather context + sensor-based health advisories</p>
        </div>
        <div class="connection-pill" :class="store.isConnected ? 'online' : 'offline'">
          <span class="pill-dot"></span>
          {{ store.isConnected ? 'Sensor Online' : 'Sensor Offline' }}
        </div>
      </div>

      <!-- ADVISORY CARDS (sensor-based) -->
      <div class="advisory-grid" v-if="store.isConnected || store.latestReading.temperature !== 0">
        <div
          v-for="adv in advisories"
          :key="adv.id"
          class="adv-card"
          :style="{ '--accent': adv.color }"
        >
          <div class="adv-top">
            <div class="adv-icon">{{ adv.icon }}</div>
            <div class="adv-severity" :style="{ background: adv.color + '22', color: adv.color, borderColor: adv.color }">
              {{ adv.severity }}
            </div>
          </div>
          <h3 class="adv-title">{{ adv.title }}</h3>
          <p class="adv-body">{{ adv.body }}</p>
          <div class="adv-value">
            <span class="adv-val-num">{{ adv.value }}</span>
            <span class="adv-val-unit">{{ adv.unit }}</span>
          </div>
          <div class="adv-action" v-if="adv.action">
            <span class="action-icon">→</span> {{ adv.action }}
          </div>
        </div>
      </div>

      <!-- LIVE KINGSTON WEATHER (Open-Meteo API) -->
      <div class="weather-section">
        <div class="section-header">
          <h2 class="section-title">Kingston, Jamaica <span class="accent">— External Weather</span></h2>
          <button class="refresh-btn" @click="fetchExternalWeather">
            <span :class="{ spinning: weatherLoading }">⟳</span> Refresh
          </button>
        </div>

        <div v-if="weatherLoading" class="weather-skeleton">
          <div class="skel-bar" v-for="i in 4" :key="i"></div>
        </div>

        <div v-else-if="weatherData" class="weather-grid">
          <div class="weather-card main-weather">
            <div class="weather-big-temp">{{ weatherData.current.temperature_2m.toFixed(1) }}°C</div>
            <div class="weather-condition">{{ weatherCondition }}</div>
            <div class="weather-loc">📍 Kingston (17.99°N, 76.79°W)</div>
            <div class="weather-sub-grid">
              <div class="wsub"><span class="wlabel">Feels Like</span><span class="wval">{{ weatherData.current.apparent_temperature?.toFixed(1) ?? '—' }}°C</span></div>
              <div class="wsub"><span class="wlabel">Humidity</span><span class="wval">{{ weatherData.current.relative_humidity_2m }}%</span></div>
              <div class="wsub"><span class="wlabel">Wind</span><span class="wval">{{ weatherData.current.wind_speed_10m?.toFixed(1) ?? '—' }} km/h</span></div>
              <div class="wsub"><span class="wlabel">Cloud Cover</span><span class="wval">{{ weatherData.current.cloud_cover ?? '—' }}%</span></div>
            </div>
          </div>

          <div class="weather-compare">
            <h3 class="compare-title">Sensor vs External Comparison</h3>
            <div class="compare-row" v-for="comp in comparisons" :key="comp.label">
              <span class="comp-label">{{ comp.label }}</span>
              <div class="comp-bars">
                <div class="comp-bar-wrap">
                  <div class="comp-bar sensor-bar" :style="{ width: comp.sensorPct + '%' }"></div>
                  <span class="comp-tag">Sensor: {{ comp.sensorVal }}</span>
                </div>
                <div class="comp-bar-wrap">
                  <div class="comp-bar ext-bar" :style="{ width: comp.extPct + '%' }"></div>
                  <span class="comp-tag">External: {{ comp.extVal }}</span>
                </div>
              </div>
              <div class="comp-diff" :style="{ color: comp.diffColor }">{{ comp.diff }}</div>
            </div>
          </div>
        </div>

        <div v-else class="weather-error">
          <div class="error-emoji">🌐</div>
          <p>Could not load external weather data. Check network connectivity.</p>
          <button class="retry-btn" @click="fetchExternalWeather">Retry</button>
        </div>
      </div>

      <!-- WEATHER GAME (shown when sensor offline) -->
      <div class="game-section" v-if="!store.isConnected">
        <div class="game-header">
          <h2 class="game-title">🎮 Weather Prediction Game</h2>
          <p class="game-desc">While the sensor is offline, test your meteorology skills! Predict today's Kingston weather.</p>
        </div>
        <div class="game-body">
          <div class="game-prompt">
            <p class="prompt-q">{{ currentQuestion.question }}</p>
            <div class="game-options">
              <button
                v-for="opt in currentQuestion.options"
                :key="opt.value"
                :class="['game-opt', {
                  selected: selectedAnswer === opt.value,
                  correct: answered && opt.value === currentQuestion.correct,
                  wrong: answered && selectedAnswer === opt.value && opt.value !== currentQuestion.correct
                }]"
                @click="answerQuestion(opt.value)"
                :disabled="answered"
              >{{ opt.label }}</button>
            </div>
            <div v-if="answered" class="game-feedback" :class="isCorrect ? 'correct-fb' : 'wrong-fb'">
              <span>{{ isCorrect ? '✅ Correct!' : '❌ Not quite.' }}</span>
              {{ currentQuestion.explanation }}
            </div>
            <div class="game-score">Score: {{ score }} / {{ totalAnswered }}</div>
            <button v-if="answered" class="next-btn" @click="nextQuestion">Next Question →</button>
          </div>
        </div>
      </div>

      <!-- HEALTH ADVISORIES -->
      <div class="health-section">
        <h2 class="section-title">General Health Advisories <span class="accent">— Kingston Climate</span></h2>
        <div class="health-list">
          <div class="health-item" v-for="h in healthAdvisories" :key="h.id">
            <div class="health-icon">{{ h.icon }}</div>
            <div>
              <div class="health-title">{{ h.title }}</div>
              <div class="health-body">{{ h.body }}</div>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted } from 'vue'
import { useMqttStore } from '@/stores/mqttStore'

const store = useMqttStore()

// External weather
const weatherData = ref(null)
const weatherLoading = ref(false)

async function fetchExternalWeather() {
  weatherLoading.value = true
  try {
    const url = 'https://api.open-meteo.com/v1/forecast?latitude=17.9971&longitude=-76.7936&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,cloud_cover,wind_speed_10m&timezone=America/Jamaica'
    const res = await fetch(url)
    const data = await res.json()
    weatherData.value = data
  } catch (e) {
    weatherData.value = null
    console.warn('Weather fetch failed', e)
  }
  weatherLoading.value = false
}

const WMO_CODES = {
  0: 'Clear Sky', 1: 'Mainly Clear', 2: 'Partly Cloudy', 3: 'Overcast',
  45: 'Foggy', 48: 'Icy Fog', 51: 'Light Drizzle', 53: 'Drizzle', 55: 'Heavy Drizzle',
  61: 'Light Rain', 63: 'Rain', 65: 'Heavy Rain', 71: 'Light Snow', 80: 'Rain Showers',
  95: 'Thunderstorm', 96: 'Thunderstorm w/ Hail'
}

const weatherCondition = computed(() => {
  if (!weatherData.value) return '—'
  return WMO_CODES[weatherData.value.current.weather_code] ?? 'Unknown'
})

// Sensor-based advisories
const advisories = computed(() => {
  const t = store.latestReading.temperature
  const h = store.latestReading.humidity
  const p = store.latestReading.pressure
  const s = store.latestReading.soilMoisture
  const hi = store.latestReading.heatIndex

  const items = []

  // Heat index advisory
  if (hi >= 38) {
    items.push({ id: 'hi-danger', icon: '🔥', severity: 'DANGER', title: 'Extreme Heat Stress', body: 'Heat index exceeds 38°C. Risk of heat cramps, heat exhaustion, and heatstroke is high. Limit all outdoor activity.', value: hi.toFixed(1), unit: '°C HI', action: 'Stay hydrated, seek shade or AC immediately.', color: '#ef4444' })
  } else if (hi >= 32) {
    items.push({ id: 'hi-caution', icon: '⚠️', severity: 'CAUTION', title: 'Elevated Heat Index', body: 'Conditions feel significantly hotter than the thermometer reads. Prolonged exposure increases fatigue and heat illness risk.', value: hi.toFixed(1), unit: '°C HI', action: 'Drink water every 15–20 min during outdoor work.', color: '#f97316' })
  } else {
    items.push({ id: 'hi-ok', icon: '✅', severity: 'NORMAL', title: 'Comfortable Heat Level', body: 'Heat index is within a comfortable and safe range for typical outdoor activity.', value: hi.toFixed(1), unit: '°C HI', action: null, color: '#22c55e' })
  }

  // Humidity advisory
  if (h > 80) {
    items.push({ id: 'hum-high', icon: '💦', severity: 'HIGH', title: 'Very High Humidity', body: 'Humidity above 80% significantly reduces the body\'s ability to cool itself through sweating, amplifying heat stress.', value: h.toFixed(0), unit: '% RH', action: 'Avoid peak-hour outdoor activity (10am–3pm).', color: '#38bdf8' })
  } else if (h < 35) {
    items.push({ id: 'hum-low', icon: '🏜️', severity: 'LOW', title: 'Low Humidity', body: 'Dry air can cause respiratory irritation, dry skin and eyes. Plants and wooden surfaces may also be affected.', value: h.toFixed(0), unit: '% RH', action: 'Consider a humidifier indoors. Increase plant watering.', color: '#fbbf24' })
  } else {
    items.push({ id: 'hum-ok', icon: '🌤️', severity: 'NORMAL', title: 'Humidity Comfortable', body: 'Relative humidity is in the comfortable 35–80% range.', value: h.toFixed(0), unit: '% RH', action: null, color: '#22c55e' })
  }

  // Soil moisture advisory
  if (s < 25) {
    items.push({ id: 'soil-dry', icon: '🌵', severity: 'CRITICAL', title: 'Critical Soil Dryness', body: 'Soil moisture is critically low. Plants are likely experiencing drought stress and may wilt if not irrigated soon.', value: s.toFixed(0), unit: '% SM', action: 'Irrigate immediately. Check for root dehydration.', color: '#ef4444' })
  } else if (s < 45) {
    items.push({ id: 'soil-low', icon: '🌿', severity: 'LOW', title: 'Low Soil Moisture', body: 'Soil is below optimal hydration. Most crops and plants prefer 45–70% for healthy growth.', value: s.toFixed(0), unit: '% SM', action: 'Schedule irrigation within the next 24 hours.', color: '#f97316' })
  } else if (s > 85) {
    items.push({ id: 'soil-sat', icon: '🌊', severity: 'HIGH', title: 'Soil Saturation Risk', body: 'Extremely high soil moisture can cause waterlogging, anaerobic conditions and root rot in most plant species.', value: s.toFixed(0), unit: '% SM', action: 'Check drainage. Halt irrigation until levels drop.', color: '#818cf8' })
  } else {
    items.push({ id: 'soil-ok', icon: '🌱', severity: 'OPTIMAL', title: 'Soil Moisture Healthy', body: 'Soil moisture is within the optimal range for most crops and garden plants.', value: s.toFixed(0), unit: '% SM', action: null, color: '#22c55e' })
  }

  // Pressure advisory
  if (p < 1000) {
    items.push({ id: 'pres-low', icon: '⛈️', severity: 'WATCH', title: 'Low Pressure System', body: 'Pressure below 1000 hPa often precedes stormy weather, heavy rain or gusty winds in tropical environments like Kingston.', value: p.toFixed(1), unit: 'hPa', action: 'Monitor weather alerts. Secure loose outdoor items.', color: '#f97316' })
  } else if (p > 1022) {
    items.push({ id: 'pres-high', icon: '☀️', severity: 'CLEAR', title: 'High Pressure Stable', body: 'High pressure typically brings stable, fair weather with reduced chance of precipitation.', value: p.toFixed(1), unit: 'hPa', action: null, color: '#22c55e' })
  }

  return items
})

// Comparisons
const comparisons = computed(() => {
  if (!weatherData.value) return []
  const ext = weatherData.value.current
  const sensor = store.latestReading

  return [
    {
      label: 'Temperature',
      sensorVal: sensor.temperature.toFixed(1) + '°C',
      extVal: ext.temperature_2m.toFixed(1) + '°C',
      sensorPct: Math.min((sensor.temperature / 45) * 100, 100),
      extPct: Math.min((ext.temperature_2m / 45) * 100, 100),
      diff: Math.abs(sensor.temperature - ext.temperature_2m) < 1 ? '✓ Close match' : `Δ ${(sensor.temperature - ext.temperature_2m).toFixed(1)}°C`,
      diffColor: Math.abs(sensor.temperature - ext.temperature_2m) < 2 ? '#22c55e' : '#f97316'
    },
    {
      label: 'Humidity',
      sensorVal: sensor.humidity.toFixed(0) + '%',
      extVal: ext.relative_humidity_2m + '%',
      sensorPct: sensor.humidity,
      extPct: ext.relative_humidity_2m,
      diff: `Δ ${Math.abs(sensor.humidity - ext.relative_humidity_2m).toFixed(0)}%`,
      diffColor: Math.abs(sensor.humidity - ext.relative_humidity_2m) < 5 ? '#22c55e' : '#f97316'
    }
  ]
})

// Weather game
const questions = [
  {
    question: 'Kingston averages above 30°C in summer. If humidity is at 85%, what is the likely heat index range?',
    options: [{ value: 'a', label: '28–30°C' }, { value: 'b', label: '35–40°C' }, { value: 'c', label: '42–46°C' }, { value: 'd', label: '50°C+' }],
    correct: 'c',
    explanation: 'At 30°C and 85% humidity, the heat index typically falls in the 42–46°C danger range due to reduced evaporative cooling.'
  },
  {
    question: 'Barometric pressure drops from 1015 to 998 hPa over 3 hours. What does this signal?',
    options: [{ value: 'a', label: 'Clear skies incoming' }, { value: 'b', label: 'Approaching storm or heavy rain' }, { value: 'c', label: 'Temperature will drop slightly' }, { value: 'd', label: 'Drier air' }],
    correct: 'b',
    explanation: 'A rapid pressure drop of 3+ hPa per hour is a classic sign of an approaching low-pressure weather system — storms or heavy rain are likely.'
  },
  {
    question: 'Soil moisture reads 18% for 3 consecutive days during dry season. What should happen?',
    options: [{ value: 'a', label: 'Nothing, plants are fine' }, { value: 'b', label: 'Irrigate within 24 hours' }, { value: 'c', label: 'Wait for rain' }, { value: 'd', label: 'Add fertiliser' }],
    correct: 'b',
    explanation: 'Below 25% soil moisture puts plants in drought stress. At 18%, irrigation is urgent, especially during dry season with low rain probability.'
  },
  {
    question: 'The heat index is 41°C but air temperature is only 33°C. What is the primary driver?',
    options: [{ value: 'a', label: 'Wind speed is low' }, { value: 'b', label: 'Very high humidity (>80%)' }, { value: 'c', label: 'Soil is dry' }, { value: 'd', label: 'Pressure is high' }],
    correct: 'b',
    explanation: 'When humidity is above 80%, sweat cannot evaporate efficiently, so the body feels much hotter. High humidity is the primary heat index amplifier.'
  }
]

const currentIdx = ref(0)
const selectedAnswer = ref(null)
const answered = ref(false)
const score = ref(0)
const totalAnswered = ref(0)

const currentQuestion = computed(() => questions[currentIdx.value])
const isCorrect = computed(() => selectedAnswer.value === currentQuestion.value.correct)

function answerQuestion(val) {
  if (answered.value) return
  selectedAnswer.value = val
  answered.value = true
  totalAnswered.value++
  if (isCorrect.value) score.value++
}

function nextQuestion() {
  currentIdx.value = (currentIdx.value + 1) % questions.length
  selectedAnswer.value = null
  answered.value = false
}

const healthAdvisories = [
  { id: 1, icon: '💧', title: 'Stay Hydrated', body: 'Drink at least 2–3L of water daily in Kingston\'s tropical climate, especially when the heat index exceeds 35°C.' },
  { id: 2, icon: '🕶️', title: 'UV Protection', body: 'Jamaica sits at low latitude. UV index regularly reaches 10+ (extreme). Apply SPF 30+ sunscreen when outdoors between 9am–4pm.' },
  { id: 3, icon: '🌬️', title: 'Ventilation', body: 'High humidity indoors can promote mould growth. Ensure adequate cross-ventilation in enclosed spaces.' },
  { id: 4, icon: '🌿', title: 'Plant Care', body: 'Monitor soil moisture closely during dry season (Dec–Apr). Most local crops perform best at 45–65% soil moisture.' },
  { id: 5, icon: '⚡', title: 'Storm Awareness', body: 'Hurricane season runs June–November. Monitor barometric pressure and JMET alerts during this period.' }
]

onMounted(() => {
  store.initMqtt()
  store.startAutoRefresh(5000)
  fetchExternalWeather()
})
</script>

<style scoped>
.advisory-root {
  min-height: 100vh;
  background: #020617;
  font-family: 'DM Mono', 'Fira Code', monospace;
}
.advisory-content {
  padding: 28px 32px 60px;
  max-width: 1400px;
  margin: 0 auto;
}

.page-header {
  display: flex;
  justify-content: space-between;
  align-items: flex-start;
  margin-bottom: 28px;
  padding-bottom: 20px;
  border-bottom: 1px solid rgba(56,189,248,0.12);
}
.page-title { font-size: 36px; font-weight: 800; color: #f1f5f9; margin: 0 0 4px; }
.accent { color: #38bdf8; }
.page-subtitle { color: #475569; font-size: 13px; margin: 0; }
.connection-pill {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 8px 16px;
  border-radius: 100px;
  font-size: 12px;
  font-weight: 600;
  letter-spacing: 0.5px;
  border: 1px solid;
}
.connection-pill.online { background: rgba(34,197,94,0.1); border-color: rgba(34,197,94,0.3); color: #22c55e; }
.connection-pill.offline { background: rgba(239,68,68,0.1); border-color: rgba(239,68,68,0.3); color: #ef4444; }
.pill-dot {
  width: 7px; height: 7px;
  border-radius: 50%;
  background: currentColor;
  animation: blink 1.4s infinite;
}
@keyframes blink { 0%, 100% { opacity: 1; } 50% { opacity: 0.2; } }

/* ADVISORY CARDS */
.advisory-grid {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(280px, 1fr));
  gap: 16px;
  margin-bottom: 28px;
}
.adv-card {
  background: rgba(15,23,42,0.9);
  border: 1px solid rgba(51,65,85,0.5);
  border-left: 3px solid var(--accent);
  border-radius: 14px;
  padding: 20px;
  position: relative;
  overflow: hidden;
  backdrop-filter: blur(10px);
}
.adv-card::before {
  content: '';
  position: absolute;
  inset: 0;
  background: linear-gradient(135deg, var(--accent) 0%, transparent 60%);
  opacity: 0.04;
}
.adv-top { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
.adv-icon { font-size: 24px; }
.adv-severity {
  font-size: 9px;
  padding: 3px 10px;
  border-radius: 100px;
  border: 1px solid;
  font-weight: 700;
  letter-spacing: 1.5px;
}
.adv-title { font-size: 15px; font-weight: 700; color: #e2e8f0; margin: 0 0 8px; }
.adv-body { font-size: 12px; color: #475569; line-height: 1.6; margin: 0 0 12px; }
.adv-value { display: flex; align-items: baseline; gap: 4px; margin-bottom: 8px; }
.adv-val-num { font-size: 28px; font-weight: 800; color: var(--accent); }
.adv-val-unit { font-size: 12px; color: #475569; }
.adv-action {
  font-size: 11px;
  color: #64748b;
  border-top: 1px solid rgba(51,65,85,0.4);
  padding-top: 10px;
  display: flex;
  gap: 6px;
  align-items: flex-start;
}
.action-icon { color: var(--accent); font-style: normal; }

/* EXTERNAL WEATHER */
.weather-section {
  background: rgba(15,23,42,0.85);
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 16px;
  padding: 24px;
  margin-bottom: 24px;
}
.section-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 20px;
}
.section-title { font-size: 18px; color: #e2e8f0; margin: 0; font-weight: 700; }
.refresh-btn {
  background: rgba(56,189,248,0.1);
  border: 1px solid rgba(56,189,248,0.25);
  color: #38bdf8;
  padding: 7px 14px;
  border-radius: 8px;
  cursor: pointer;
  font-size: 12px;
  font-family: monospace;
  display: flex;
  align-items: center;
  gap: 6px;
}
.spinning { animation: spin 1s linear infinite; display: inline-block; }
@keyframes spin { to { transform: rotate(360deg); } }

.weather-skeleton { display: flex; flex-direction: column; gap: 12px; }
.skel-bar {
  height: 40px;
  background: rgba(30,41,59,0.6);
  border-radius: 8px;
  animation: shimmer 1.5s infinite;
}
@keyframes shimmer { 0%, 100% { opacity: 0.4; } 50% { opacity: 0.8; } }

.weather-grid { display: grid; grid-template-columns: 1fr 2fr; gap: 20px; }
.main-weather {
  background: rgba(30,41,59,0.6);
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 14px;
  padding: 24px;
  display: flex;
  flex-direction: column;
  gap: 8px;
}
.weather-big-temp { font-size: 52px; font-weight: 800; color: #f1f5f9; line-height: 1; }
.weather-condition { font-size: 16px; color: #38bdf8; font-weight: 600; }
.weather-loc { font-size: 11px; color: #475569; }
.weather-sub-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-top: 8px; }
.wsub { display: flex; flex-direction: column; gap: 2px; }
.wlabel { font-size: 9px; color: #475569; letter-spacing: 1px; }
.wval { font-size: 14px; color: #94a3b8; font-weight: 600; }

.weather-compare {
  background: rgba(30,41,59,0.4);
  border: 1px solid rgba(51,65,85,0.4);
  border-radius: 14px;
  padding: 20px;
}
.compare-title { font-size: 14px; color: #e2e8f0; margin: 0 0 16px; font-weight: 700; }
.compare-row { margin-bottom: 16px; }
.comp-label { font-size: 11px; color: #475569; letter-spacing: 1px; display: block; margin-bottom: 6px; }
.comp-bars { display: flex; flex-direction: column; gap: 6px; }
.comp-bar-wrap { display: flex; align-items: center; gap: 10px; }
.comp-bar {
  height: 8px;
  border-radius: 8px;
  transition: width 0.8s ease;
  min-width: 4px;
}
.sensor-bar { background: linear-gradient(90deg, #f97316, #fbbf24); }
.ext-bar { background: linear-gradient(90deg, #38bdf8, #818cf8); }
.comp-tag { font-size: 11px; color: #64748b; white-space: nowrap; }
.comp-diff { font-size: 11px; margin-top: 4px; font-weight: 600; }

.weather-error { text-align: center; padding: 40px; color: #475569; }
.error-emoji { font-size: 40px; margin-bottom: 12px; }
.retry-btn {
  background: rgba(56,189,248,0.1);
  border: 1px solid rgba(56,189,248,0.25);
  color: #38bdf8;
  padding: 8px 20px;
  border-radius: 8px;
  cursor: pointer;
  font-family: monospace;
  margin-top: 12px;
}

/* GAME SECTION */
.game-section {
  background: rgba(15,23,42,0.85);
  border: 1px solid rgba(56,189,248,0.2);
  border-radius: 16px;
  padding: 24px;
  margin-bottom: 24px;
}
.game-header { margin-bottom: 20px; }
.game-title { font-size: 20px; color: #e2e8f0; margin: 0 0 6px; font-weight: 700; }
.game-desc { font-size: 12px; color: #475569; margin: 0; }
.prompt-q { font-size: 15px; color: #e2e8f0; margin-bottom: 16px; line-height: 1.6; }
.game-options { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 16px; }
.game-opt {
  padding: 14px 16px;
  background: rgba(30,41,59,0.7);
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 10px;
  color: #94a3b8;
  cursor: pointer;
  font-family: monospace;
  font-size: 13px;
  text-align: left;
  transition: all 0.2s;
}
.game-opt:hover:not(:disabled) { border-color: #38bdf8; color: #e2e8f0; }
.game-opt.selected { border-color: #38bdf8; color: #38bdf8; }
.game-opt.correct { border-color: #22c55e; background: rgba(34,197,94,0.12); color: #22c55e; }
.game-opt.wrong { border-color: #ef4444; background: rgba(239,68,68,0.12); color: #ef4444; }
.game-opt:disabled { cursor: default; }
.game-feedback {
  padding: 12px 16px;
  border-radius: 10px;
  font-size: 12px;
  line-height: 1.6;
  margin-bottom: 12px;
  display: flex;
  flex-direction: column;
  gap: 6px;
}
.correct-fb { background: rgba(34,197,94,0.1); border: 1px solid rgba(34,197,94,0.25); color: #86efac; }
.wrong-fb { background: rgba(239,68,68,0.1); border: 1px solid rgba(239,68,68,0.25); color: #fca5a5; }
.game-score { font-size: 13px; color: #475569; margin-bottom: 12px; }
.next-btn {
  background: rgba(56,189,248,0.1);
  border: 1px solid rgba(56,189,248,0.3);
  color: #38bdf8;
  padding: 10px 20px;
  border-radius: 10px;
  cursor: pointer;
  font-family: monospace;
  font-size: 13px;
  transition: all 0.2s;
}
.next-btn:hover { background: rgba(56,189,248,0.2); }

/* HEALTH ADVISORIES */
.health-section {
  background: rgba(15,23,42,0.85);
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 16px;
  padding: 24px;
}
.health-list { display: flex; flex-direction: column; gap: 12px; margin-top: 16px; }
.health-item {
  display: flex;
  gap: 14px;
  align-items: flex-start;
  padding: 14px;
  background: rgba(30,41,59,0.4);
  border-radius: 10px;
  border: 1px solid rgba(51,65,85,0.3);
}
.health-icon { font-size: 22px; flex-shrink: 0; }
.health-title { font-size: 13px; color: #e2e8f0; font-weight: 700; margin-bottom: 4px; }
.health-body { font-size: 12px; color: #475569; line-height: 1.6; }

@media (max-width: 900px) {
  .weather-grid { grid-template-columns: 1fr; }
  .game-options { grid-template-columns: 1fr; }
  .advisory-content { padding: 16px; }
  .page-header { flex-direction: column; gap: 12px; }
}
</style>