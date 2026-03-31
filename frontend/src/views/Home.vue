<template>
  <div class="home-root">
    <!-- Animated particle canvas background -->
    <canvas ref="particleCanvas" class="particle-canvas"></canvas>

    <div class="home-content">
      <!-- HERO HEADER -->
      <div class="hero-header">
        <div class="hero-left">
          <div class="station-badge">
            <span class="badge-dot" :class="{ connected: store.isConnected, disconnected: !store.isConnected }"></span>
            <span class="badge-text">{{ store.isConnected ? 'LIVE' : 'OFFLINE' }}</span>
          </div>
          <h1 class="hero-title">Metro<span class="accent">Metrics</span></h1>
          <p class="hero-subtitle">UWI Mona • Kingston, Jamaica • Environmental Station</p>
        </div>
        <div class="hero-right">
          <div class="last-updated">
            <span class="update-icon">⟳</span>
            <span>{{ lastUpdatedText }}</span>
          </div>
          <button class="unit-toggle" @click="store.toggleUnit()">
            {{ store.useFahrenheit ? '°F → °C' : '°C → °F' }}
          </button>
        </div>
      </div>

      <!-- METRIC CARDS GRID -->
      <div class="metrics-grid">
        <!-- Temperature -->
        <div class="metric-card temp-card" :class="{ pulse: tempChanged }">
          <div class="card-header">
            <div class="card-icon temp-icon">🌡️</div>
            <div class="card-label">TEMPERATURE</div>
            <div class="trend-badge" :class="trendClass('temperature')">
              {{ trendIcon('temperature') }}
            </div>
          </div>
          <div class="card-value">
            <span class="value-number">{{ store.displayTemp }}</span>
            <span class="value-unit">{{ store.displayTempUnit }}</span>
          </div>
          <div class="card-sub">
            <span class="sub-label">Feels like</span>
            <span class="sub-value">{{ store.displayHeatIndex }}{{ store.displayTempUnit }}</span>
            <span class="heat-badge" :style="{ background: store.heatStress.color + '22', color: store.heatStress.color, borderColor: store.heatStress.color }">
              {{ store.heatStress.label }}
            </span>
          </div>
          <div class="card-minmax" v-if="store.dailyStats.temperature.min !== null">
            <span class="mm-item"><span class="mm-label">↓</span> {{ store.dailyStats.temperature.min.toFixed(1) }}{{ store.displayTempUnit }}</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label avg">≈</span> {{ store.dailyStats.temperature.avg.toFixed(1) }}{{ store.displayTempUnit }}</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label up">↑</span> {{ store.dailyStats.temperature.max.toFixed(1) }}{{ store.displayTempUnit }}</span>
          </div>
          <div class="card-bar">
            <div class="bar-fill temp-fill" :style="{ width: tempPercent + '%' }"></div>
          </div>
        </div>

        <!-- Humidity -->
        <div class="metric-card hum-card" :class="{ pulse: humChanged }">
          <div class="card-header">
            <div class="card-icon hum-icon">💧</div>
            <div class="card-label">HUMIDITY</div>
            <div class="trend-badge" :class="trendClass('humidity')">
              {{ trendIcon('humidity') }}
            </div>
          </div>
          <div class="card-value">
            <span class="value-number">{{ store.latestReading.humidity.toFixed(0) }}</span>
            <span class="value-unit">% RH</span>
          </div>
          <div class="card-sub">
            <span class="sub-label">Comfort</span>
            <span class="sub-value">{{ humidityComfort }}</span>
          </div>
          <div class="card-minmax" v-if="store.dailyStats.humidity.min !== null">
            <span class="mm-item"><span class="mm-label">↓</span> {{ store.dailyStats.humidity.min.toFixed(0) }}%</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label avg">≈</span> {{ store.dailyStats.humidity.avg.toFixed(0) }}%</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label up">↑</span> {{ store.dailyStats.humidity.max.toFixed(0) }}%</span>
          </div>
          <div class="humidity-arc">
            <svg viewBox="0 0 100 60" class="arc-svg">
              <path d="M10 55 A40 40 0 0 1 90 55" fill="none" stroke="#1e293b" stroke-width="8" stroke-linecap="round"/>
              <path d="M10 55 A40 40 0 0 1 90 55" fill="none" stroke="#38bdf8" stroke-width="8" stroke-linecap="round"
                :stroke-dasharray="`${humArcLen} 200`" stroke-dashoffset="0"/>
              <text x="50" y="58" text-anchor="middle" fill="#94a3b8" font-size="8" font-family="monospace">0 — 100%</text>
            </svg>
          </div>
        </div>

        <!-- Pressure -->
        <div class="metric-card pres-card">
          <div class="card-header">
            <div class="card-icon pres-icon">🌀</div>
            <div class="card-label">BAROMETRIC PRESSURE</div>
            <div class="trend-badge" :class="trendClass('pressure')">
              {{ trendIcon('pressure') }}
            </div>
          </div>
          <div class="card-value">
            <span class="value-number">{{ store.latestReading.pressure.toFixed(1) }}</span>
            <span class="value-unit">hPa</span>
          </div>
          <div class="card-sub">
            <span class="sub-label">Weather outlook</span>
            <span class="sub-value">{{ pressureOutlook }}</span>
          </div>
          <div class="card-minmax" v-if="store.dailyStats.pressure.min !== null">
            <span class="mm-item"><span class="mm-label">↓</span> {{ store.dailyStats.pressure.min.toFixed(0) }}</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label avg">≈</span> {{ store.dailyStats.pressure.avg.toFixed(0) }}</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label up">↑</span> {{ store.dailyStats.pressure.max.toFixed(0) }}</span>
          </div>
          <div class="pressure-gauge">
            <div class="gauge-needle" :style="{ transform: `rotate(${pressureNeedleAngle}deg)` }"></div>
            <div class="gauge-labels">
              <span>LOW</span><span>NORM</span><span>HIGH</span>
            </div>
          </div>
        </div>

        <!-- Soil Moisture -->
        <div class="metric-card soil-card">
          <div class="card-header">
            <div class="card-icon soil-icon">🌱</div>
            <div class="card-label">SOIL MOISTURE</div>
            <div class="trend-badge" :class="trendClass('soilMoisture')">
              {{ trendIcon('soilMoisture') }}
            </div>
          </div>
          <div class="card-value">
            <span class="value-number">{{ store.latestReading.soilMoisture.toFixed(0) }}</span>
            <span class="value-unit">%</span>
          </div>
          <div class="card-sub">
            <span class="soil-status-badge" :style="{ background: store.soilStatus.color + '22', color: store.soilStatus.color, borderColor: store.soilStatus.color }">
              {{ store.soilStatus.label }}
            </span>
          </div>
          <div class="card-minmax" v-if="store.dailyStats.soilMoisture.min !== null">
            <span class="mm-item"><span class="mm-label">↓</span> {{ store.dailyStats.soilMoisture.min.toFixed(0) }}%</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label avg">≈</span> {{ store.dailyStats.soilMoisture.avg.toFixed(0) }}%</span>
            <span class="mm-sep">|</span>
            <span class="mm-item"><span class="mm-label up">↑</span> {{ store.dailyStats.soilMoisture.max.toFixed(0) }}%</span>
          </div>
          <div class="soil-bar-container">
            <div class="soil-bar-track">
              <div class="soil-bar-fill" :style="{ width: store.latestReading.soilMoisture + '%', background: store.soilStatus.color }"></div>
              <div class="soil-bar-markers">
                <span style="left:25%">25</span>
                <span style="left:45%">45</span>
                <span style="left:70%">70</span>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- LIVE TEMPERATURE CHART -->
      <div class="chart-section">
        <div class="chart-header">
          <div class="chart-title-block">
            <h2 class="chart-title">Temperature Timeline</h2>
            <p class="chart-desc">Live temperature readings with a 5-point moving average overlay (dashed). This helps smooth out sensor noise and reveals the true warming or cooling trend over time.</p>
          </div>
          <div class="chart-legend">
            <span class="legend-item"><span class="legend-dot" style="background:#f97316"></span> Temperature {{ store.displayTempUnit }}</span>
            <span class="legend-item"><span class="legend-dot dashed" style="background:#fbbf24"></span> 5-pt Moving Avg</span>
          </div>
        </div>
        <div class="chart-container">
          <Line :data="chartData" :options="chartOptions" />
        </div>
        <div class="chart-axis-label">
          <span class="y-axis-hint">Y-axis: Temperature in {{ store.displayTempUnit }}</span>
          <span class="x-axis-hint">X-axis: Time (last {{ store.history.length }} readings @ ~2s intervals)</span>
        </div>
      </div>

      <!-- ALTITUDE SECONDARY CARD -->
      <div class="alt-strip">
        <div class="alt-item">
          <span class="alt-icon">⛰️</span>
          <span class="alt-label">Altitude</span>
          <span class="alt-value">{{ store.latestReading.altitude.toFixed(0) }} m</span>
        </div>
        <div class="alt-item">
          <span class="alt-icon">🌡️</span>
          <span class="alt-label">Heat Index</span>
          <span class="alt-value">{{ store.displayHeatIndex }}{{ store.displayTempUnit }}</span>
          <span class="alt-badge" :style="{ color: store.heatStress.color }">{{ store.heatStress.label }}</span>
        </div>
        <div class="alt-item">
          <span class="alt-icon">🕐</span>
          <span class="alt-label">Last Update</span>
          <span class="alt-value">{{ lastUpdatedText }}</span>
        </div>
        <div class="alt-item">
          <span class="alt-icon">📡</span>
          <span class="alt-label">MQTT Status</span>
          <span class="alt-value" :style="{ color: store.isConnected ? '#22c55e' : '#ef4444' }">
            {{ store.isConnected ? 'Connected' : 'Disconnected' }}
          </span>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onUnmounted, watch, nextTick } from 'vue'
import { useMqttStore } from '@/stores/mqttStore'
import { Line } from 'vue-chartjs'
import {
  Chart as ChartJS, CategoryScale, LinearScale, PointElement,
  LineElement, Title, Tooltip, Legend, Filler
} from 'chart.js'

ChartJS.register(CategoryScale, LinearScale, PointElement, LineElement, Title, Tooltip, Legend, Filler)

const store = useMqttStore()
const particleCanvas = ref(null)
const tempChanged = ref(false)
const humChanged = ref(false)
let animFrame = null
let particles = []

// Particle animation
function initParticles() {
  const canvas = particleCanvas.value
  if (!canvas) return
  const ctx = canvas.getContext('2d')
  canvas.width = window.innerWidth
  canvas.height = window.innerHeight

  particles = Array.from({ length: 60 }, () => ({
    x: Math.random() * canvas.width,
    y: Math.random() * canvas.height,
    r: Math.random() * 2 + 0.5,
    dx: (Math.random() - 0.5) * 0.4,
    dy: (Math.random() - 0.5) * 0.4,
    opacity: Math.random() * 0.5 + 0.1
  }))

  function animate() {
    ctx.clearRect(0, 0, canvas.width, canvas.height)
    particles.forEach(p => {
      p.x += p.dx
      p.y += p.dy
      if (p.x < 0 || p.x > canvas.width) p.dx *= -1
      if (p.y < 0 || p.y > canvas.height) p.dy *= -1
      ctx.beginPath()
      ctx.arc(p.x, p.y, p.r, 0, Math.PI * 2)
      ctx.fillStyle = `rgba(56, 189, 248, ${p.opacity})`
      ctx.fill()
    })
    // Draw connecting lines
    particles.forEach((p, i) => {
      particles.slice(i + 1).forEach(q => {
        const dist = Math.hypot(p.x - q.x, p.y - q.y)
        if (dist < 100) {
          ctx.beginPath()
          ctx.moveTo(p.x, p.y)
          ctx.lineTo(q.x, q.y)
          ctx.strokeStyle = `rgba(56, 189, 248, ${0.12 * (1 - dist / 100)})`
          ctx.stroke()
        }
      })
    })
    animFrame = requestAnimationFrame(animate)
  }
  animate()
}

const lastUpdatedText = computed(() => {
  if (!store.lastUpdated) return 'Waiting...'
  return store.lastUpdated.toLocaleTimeString()
})

const humidityComfort = computed(() => {
  const h = store.latestReading.humidity
  if (h < 30) return 'Too Dry'
  if (h < 50) return 'Comfortable'
  if (h < 70) return 'Humid'
  return 'Very Humid'
})

const pressureOutlook = computed(() => {
  const p = store.latestReading.pressure
  if (p < 1000) return 'Storm Likely'
  if (p < 1010) return 'Cloudy/Rain'
  if (p < 1020) return 'Partly Cloudy'
  return 'Clear & Stable'
})

const pressureNeedleAngle = computed(() => {
  const p = store.latestReading.pressure
  return Math.min(Math.max(((p - 980) / 60) * 180 - 90, -90), 90)
})

const tempPercent = computed(() => {
  const t = store.latestReading.temperature
  return Math.min(Math.max(((t - 15) / 25) * 100, 0), 100)
})

const humArcLen = computed(() => {
  return (store.latestReading.humidity / 100) * 125
})

function trendClass(variable) {
  const t = store.trend[variable]
  return { 'trend-up': t === 'up', 'trend-down': t === 'down', 'trend-stable': t === 'stable' }
}

function trendIcon(variable) {
  const t = store.trend[variable]
  if (t === 'up') return '↑'
  if (t === 'down') return '↓'
  return '—'
}

// Chart
const chartData = computed(() => {
  const hist = store.history.slice(-60)
  const mavg = store.movingAverage.slice(-60)
  const labels = hist.map(d => new Date(d.timestamp).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', second: '2-digit' }))
  const temps = store.useFahrenheit ? hist.map(d => (d.temperature * 9/5 + 32)) : hist.map(d => d.temperature)
  const mavgTemps = store.useFahrenheit ? mavg.map(v => (v * 9/5 + 32)) : mavg

  return {
    labels,
    datasets: [
      {
        label: `Temperature (${store.displayTempUnit})`,
        data: temps,
        borderColor: '#f97316',
        backgroundColor: 'rgba(249, 115, 22, 0.08)',
        borderWidth: 2.5,
        fill: true,
        tension: 0.4,
        pointRadius: 0,
        pointHoverRadius: 5,
        pointHoverBackgroundColor: '#f97316'
      },
      {
        label: '5-pt Moving Avg',
        data: mavgTemps,
        borderColor: '#fbbf24',
        borderWidth: 1.5,
        borderDash: [6, 4],
        fill: false,
        tension: 0.4,
        pointRadius: 0
      }
    ]
  }
})

const chartOptions = {
  responsive: true,
  maintainAspectRatio: false,
  animation: { duration: 300 },
  interaction: { mode: 'index', intersect: false },
  plugins: {
    legend: { display: false },
    tooltip: {
      backgroundColor: '#0f172a',
      borderColor: '#334155',
      borderWidth: 1,
      titleColor: '#94a3b8',
      bodyColor: '#f1f5f9',
      padding: 12
    }
  },
  scales: {
    x: {
      ticks: { color: '#64748b', maxTicksLimit: 8, font: { family: 'monospace', size: 10 } },
      grid: { color: 'rgba(51,65,85,0.4)' }
    },
    y: {
      ticks: { color: '#64748b', font: { family: 'monospace', size: 11 }, callback: v => v.toFixed(1) + (store.useFahrenheit ? '°F' : '°C') },
      grid: { color: 'rgba(51,65,85,0.4)' }
    }
  }
}

// Watch for value changes to trigger pulse
watch(() => store.latestReading.temperature, () => {
  tempChanged.value = true
  setTimeout(() => { tempChanged.value = false }, 800)
})
watch(() => store.latestReading.humidity, () => {
  humChanged.value = true
  setTimeout(() => { humChanged.value = false }, 800)
})

onMounted(async () => {
  store.initMqtt()
  await store.fetchLatest()
  store.startAutoRefresh(5000)
  await nextTick()
  initParticles()
  window.addEventListener('resize', () => {
    if (particleCanvas.value) {
      particleCanvas.value.width = window.innerWidth
      particleCanvas.value.height = window.innerHeight
    }
  })
})

onUnmounted(() => {
  store.stopAutoRefresh()
  if (animFrame) cancelAnimationFrame(animFrame)
})
</script>

<style scoped>
.home-root {
  min-height: 100vh;
  background: #020617;
  position: relative;
  overflow-x: hidden;
  font-family: 'DM Mono', 'Fira Code', monospace;
}

.particle-canvas {
  position: fixed;
  top: 0; left: 0;
  width: 100%; height: 100%;
  z-index: 0;
  pointer-events: none;
  opacity: 0.6;
}

.home-content {
  position: relative;
  z-index: 1;
  padding: 28px 32px 48px;
  max-width: 1400px;
  margin: 0 auto;
}

/* HERO */
.hero-header {
  display: flex;
  justify-content: space-between;
  align-items: flex-end;
  margin-bottom: 36px;
  padding-bottom: 20px;
  border-bottom: 1px solid rgba(56,189,248,0.15);
}
.station-badge {
  display: inline-flex;
  align-items: center;
  gap: 6px;
  background: rgba(56,189,248,0.08);
  border: 1px solid rgba(56,189,248,0.2);
  padding: 4px 12px;
  border-radius: 100px;
  margin-bottom: 8px;
}
.badge-dot {
  width: 8px; height: 8px;
  border-radius: 50%;
  animation: blink 1.4s infinite;
}
.badge-dot.connected { background: #22c55e; }
.badge-dot.disconnected { background: #ef4444; animation: none; }
@keyframes blink {
  0%, 100% { opacity: 1; }
  50% { opacity: 0.2; }
}
.badge-text { font-size: 11px; letter-spacing: 2px; color: #38bdf8; font-weight: 600; }
.hero-title {
  font-size: 42px;
  font-weight: 800;
  color: #f1f5f9;
  letter-spacing: -1px;
  margin: 0;
  line-height: 1.1;
  font-family: 'DM Mono', monospace;
}
.accent { color: #38bdf8; }
.hero-subtitle { color: #475569; font-size: 13px; margin: 4px 0 0; letter-spacing: 1px; }
.hero-right { display: flex; flex-direction: column; align-items: flex-end; gap: 8px; }
.last-updated { color: #475569; font-size: 12px; display: flex; align-items: center; gap: 6px; }
.update-icon { animation: spin 4s linear infinite; display: inline-block; }
@keyframes spin { to { transform: rotate(360deg); } }
.unit-toggle {
  background: rgba(56,189,248,0.1);
  border: 1px solid rgba(56,189,248,0.3);
  color: #38bdf8;
  padding: 6px 16px;
  border-radius: 8px;
  cursor: pointer;
  font-size: 12px;
  font-family: monospace;
  transition: all 0.2s;
}
.unit-toggle:hover { background: rgba(56,189,248,0.2); }

/* METRICS GRID */
.metrics-grid {
  display: grid;
  grid-template-columns: repeat(4, 1fr);
  gap: 16px;
  margin-bottom: 28px;
}

.metric-card {
  background: rgba(15, 23, 42, 0.85);
  border: 1px solid rgba(51, 65, 85, 0.6);
  border-radius: 16px;
  padding: 20px;
  backdrop-filter: blur(12px);
  transition: border-color 0.3s, box-shadow 0.3s;
  position: relative;
  overflow: hidden;
}
.metric-card::before {
  content: '';
  position: absolute;
  top: 0; left: 0; right: 0;
  height: 2px;
  border-radius: 16px 16px 0 0;
}
.temp-card::before { background: linear-gradient(90deg, #f97316, #fb923c); }
.hum-card::before { background: linear-gradient(90deg, #38bdf8, #818cf8); }
.pres-card::before { background: linear-gradient(90deg, #a78bfa, #6366f1); }
.soil-card::before { background: linear-gradient(90deg, #22c55e, #84cc16); }

.metric-card.pulse {
  animation: cardPulse 0.6s ease;
}
@keyframes cardPulse {
  0% { box-shadow: 0 0 0 0 rgba(56,189,248,0.4); }
  70% { box-shadow: 0 0 0 12px rgba(56,189,248,0); }
  100% { box-shadow: none; }
}
.metric-card:hover {
  border-color: rgba(56,189,248,0.3);
  box-shadow: 0 0 24px rgba(56,189,248,0.08);
}

.card-header {
  display: flex;
  align-items: center;
  gap: 8px;
  margin-bottom: 12px;
}
.card-icon { font-size: 18px; }
.card-label {
  flex: 1;
  font-size: 10px;
  letter-spacing: 2px;
  color: #475569;
  font-weight: 600;
}
.trend-badge {
  font-size: 16px;
  font-weight: bold;
  padding: 2px 8px;
  border-radius: 6px;
  transition: all 0.3s;
}
.trend-up { color: #22c55e; background: rgba(34,197,94,0.12); }
.trend-down { color: #ef4444; background: rgba(239,68,68,0.12); }
.trend-stable { color: #94a3b8; background: rgba(148,163,184,0.1); }

.card-value {
  display: flex;
  align-items: baseline;
  gap: 4px;
  margin-bottom: 8px;
}
.value-number {
  font-size: 38px;
  font-weight: 800;
  color: #f1f5f9;
  line-height: 1;
  font-variant-numeric: tabular-nums;
}
.value-unit { font-size: 16px; color: #64748b; font-weight: 400; }

.card-sub {
  display: flex;
  align-items: center;
  gap: 8px;
  flex-wrap: wrap;
  margin-bottom: 12px;
}
.sub-label { font-size: 11px; color: #475569; }
.sub-value { font-size: 12px; color: #94a3b8; font-weight: 600; }
.heat-badge, .soil-status-badge {
  font-size: 10px;
  padding: 2px 8px;
  border-radius: 100px;
  border: 1px solid;
  font-weight: 600;
  letter-spacing: 0.5px;
}

.card-minmax {
  display: flex;
  align-items: center;
  gap: 6px;
  margin-bottom: 10px;
  font-size: 11px;
}
.mm-item { color: #64748b; display: flex; align-items: center; gap: 3px; }
.mm-label { font-size: 13px; }
.mm-label.avg { color: #94a3b8; }
.mm-label.up { color: #22c55e; }
.mm-sep { color: #1e293b; }

.card-bar {
  height: 4px;
  background: rgba(51,65,85,0.6);
  border-radius: 4px;
  overflow: hidden;
}
.bar-fill {
  height: 100%;
  border-radius: 4px;
  transition: width 0.8s ease;
}
.temp-fill { background: linear-gradient(90deg, #3b82f6, #f97316); }

/* Humidity arc */
.humidity-arc { margin-top: 8px; }
.arc-svg { width: 100%; max-height: 50px; }

/* Pressure gauge */
.pressure-gauge {
  margin-top: 10px;
  position: relative;
  height: 28px;
  background: linear-gradient(90deg, #3b82f6, #22c55e, #ef4444);
  border-radius: 14px;
  overflow: hidden;
}
.gauge-needle {
  position: absolute;
  left: 50%;
  top: 0;
  width: 2px;
  height: 100%;
  background: white;
  transform-origin: 50% 100%;
  transition: transform 0.8s ease;
}
.gauge-labels {
  display: flex;
  justify-content: space-between;
  padding: 0 8px;
  position: absolute;
  top: 50%;
  transform: translateY(-50%);
  width: 100%;
  font-size: 9px;
  color: rgba(255,255,255,0.8);
  font-weight: 700;
  letter-spacing: 1px;
  pointer-events: none;
}

/* Soil bar */
.soil-bar-container { margin-top: 10px; }
.soil-bar-track {
  height: 8px;
  background: rgba(51,65,85,0.6);
  border-radius: 8px;
  overflow: hidden;
  position: relative;
}
.soil-bar-fill {
  height: 100%;
  border-radius: 8px;
  transition: width 0.8s ease;
}
.soil-bar-markers {
  position: absolute;
  top: -16px;
  width: 100%;
  font-size: 9px;
  color: #475569;
}
.soil-bar-markers span { position: absolute; transform: translateX(-50%); }

/* CHART SECTION */
.chart-section {
  background: rgba(15, 23, 42, 0.85);
  border: 1px solid rgba(51, 65, 85, 0.6);
  border-radius: 16px;
  padding: 24px;
  margin-bottom: 20px;
  backdrop-filter: blur(12px);
}
.chart-header {
  display: flex;
  justify-content: space-between;
  align-items: flex-start;
  margin-bottom: 16px;
}
.chart-title { font-size: 20px; font-weight: 700; color: #f1f5f9; margin: 0 0 4px; }
.chart-desc { font-size: 12px; color: #475569; line-height: 1.5; max-width: 500px; margin: 0; }
.chart-legend { display: flex; gap: 16px; align-items: center; }
.legend-item { display: flex; align-items: center; gap: 6px; font-size: 11px; color: #64748b; }
.legend-dot { width: 12px; height: 3px; border-radius: 2px; display: inline-block; }
.legend-dot.dashed { background: repeating-linear-gradient(90deg, #fbbf24 0, #fbbf24 4px, transparent 4px, transparent 8px); }
.chart-container { height: 300px; }
.chart-axis-label {
  display: flex;
  justify-content: space-between;
  margin-top: 8px;
  font-size: 10px;
  color: #334155;
  letter-spacing: 0.5px;
}

/* ALT STRIP */
.alt-strip {
  display: grid;
  grid-template-columns: repeat(4, 1fr);
  gap: 12px;
}
.alt-item {
  background: rgba(15,23,42,0.7);
  border: 1px solid rgba(51,65,85,0.4);
  border-radius: 12px;
  padding: 14px 16px;
  display: flex;
  flex-direction: column;
  gap: 4px;
}
.alt-icon { font-size: 18px; }
.alt-label { font-size: 10px; color: #475569; letter-spacing: 1px; }
.alt-value { font-size: 15px; color: #e2e8f0; font-weight: 600; }
.alt-badge { font-size: 11px; font-weight: 600; }

@media (max-width: 1100px) {
  .metrics-grid { grid-template-columns: repeat(2, 1fr); }
  .alt-strip { grid-template-columns: repeat(2, 1fr); }
}
@media (max-width: 640px) {
  .metrics-grid { grid-template-columns: 1fr; }
  .alt-strip { grid-template-columns: 1fr; }
  .hero-header { flex-direction: column; align-items: flex-start; gap: 12px; }
  .chart-header { flex-direction: column; gap: 12px; }
  .home-content { padding: 16px; }
}
</style>