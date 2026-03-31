<template>
  <div class="graph-root">
    <div class="graph-content">
      <!-- PAGE HEADER -->
      <div class="page-header">
        <div>
          <h1 class="page-title">Analytics <span class="accent">Hub</span></h1>
          <p class="page-subtitle">Historical data explorer — visualize trends and understand your environment</p>
        </div>
        <div class="header-controls">
          <div class="time-selector">
            <button
              v-for="opt in timeOptions"
              :key="opt.value"
              :class="['time-btn', { active: selectedRange === opt.value }]"
              @click="loadRange(opt.value)"
            >{{ opt.label }}</button>
          </div>
          <button class="refresh-btn" @click="loadRange(selectedRange)">
            <span :class="{ spinning: loading }">⟳</span> Refresh
          </button>
        </div>
      </div>
 
      <!-- LOADING STATE -->
      <div v-if="loading" class="loading-bar">
        <div class="loading-fill"></div>
      </div>
 
      <!-- DAILY STATS TABLE -->
      <div class="stats-table-section" v-if="rangeData.length > 0">
        <h2 class="section-title">Period Summary</h2>
        <p class="section-desc">Statistical snapshot for the selected time window — {{ selectedRangeLabel }}.</p>
        <div class="stats-grid">
          <div class="stat-row" v-for="stat in statsSummary" :key="stat.label">
            <div class="stat-icon">{{ stat.icon }}</div>
            <div class="stat-name">{{ stat.label }}</div>
            <div class="stat-min"><span class="stat-tag down">MIN</span> {{ stat.min }}</div>
            <div class="stat-avg"><span class="stat-tag avg">AVG</span> {{ stat.avg }}</div>
            <div class="stat-max"><span class="stat-tag up">MAX</span> {{ stat.max }}</div>
            <div class="stat-bar-wrap">
              <div class="stat-bar-bg">
                <div class="stat-bar-fill" :style="{ width: stat.range + '%', background: stat.color }"></div>
              </div>
            </div>
          </div>
        </div>
      </div>
 
      <!-- TEMPERATURE CHART -->
      <div class="chart-block">
        <div class="chart-block-header">
          <div class="chart-block-icon" style="background: rgba(249,115,22,0.12); color: #f97316">🌡️</div>
          <div>
            <h2 class="chart-block-title">Temperature & Heat Index</h2>
            <p class="chart-block-desc">
              Temperature (orange) is your baseline air reading; Heat Index (red dashed) accounts for humidity's effect on how hot it actually feels.
              A rising divergence between the two signals high humidity making conditions more dangerous than the thermometer suggests.
              <strong style="color:#f97316">Y-axis: {{ store.displayTempUnit }}</strong>
            </p>
          </div>
        </div>
        <div class="chart-wrap">
          <Line :data="tempChartData" :options="tempChartOptions" />
        </div>
        <div class="chart-insight" v-if="tempInsight">
          <span class="insight-icon">💡</span> {{ tempInsight }}
        </div>
      </div>
 
      <!-- HUMIDITY CHART -->
      <div class="chart-block">
        <div class="chart-block-header">
          <div class="chart-block-icon" style="background: rgba(56,189,248,0.12); color: #38bdf8">💧</div>
          <div>
            <h2 class="chart-block-title">Relative Humidity</h2>
            <p class="chart-block-desc">
              Humidity tells us how much moisture is in the air relative to its maximum capacity.
              Comfort zones sit between 40–60% RH. Above 70% can promote mold growth and increase heat stress; below 30% causes dryness.
              The comfort band (shaded zone) helps you instantly spot exceedances.
              <strong style="color:#38bdf8">Y-axis: % Relative Humidity</strong>
            </p>
          </div>
        </div>
        <div class="chart-wrap">
          <Line :data="humChartData" :options="humChartOptions" />
        </div>
      </div>
 
      <!-- PRESSURE CHART -->
      <div class="chart-block">
        <div class="chart-block-header">
          <div class="chart-block-icon" style="background: rgba(167,139,250,0.12); color: #a78bfa">🌀</div>
          <div>
            <h2 class="chart-block-title">Barometric Pressure</h2>
            <p class="chart-block-desc">
              Barometric pressure predicts incoming weather changes. A falling pressure (especially rapid drops of &gt;3 hPa in 3 hours)
              signals approaching storms or rain. Rising pressure typically means clearing skies. The 1013 hPa standard atmosphere
              reference line (dashed) gives you an anchor for above/below-normal readings.
              <strong style="color:#a78bfa">Y-axis: hPa (hectopascals)</strong>
            </p>
          </div>
        </div>
        <div class="chart-wrap">
          <Line :data="presChartData" :options="presChartOptions" />
        </div>
      </div>
 
      <!-- SOIL MOISTURE CHART -->
      <div class="chart-block">
        <div class="chart-block-header">
          <div class="chart-block-icon" style="background: rgba(34,197,94,0.12); color: #22c55e">🌱</div>
          <div>
            <h2 class="chart-block-title">Soil Moisture</h2>
            <p class="chart-block-desc">
              Soil moisture drives plant health decisions. The critical zone (red, &lt;25%) signals plants are under drought stress.
              The optimal range (green band, 45–70%) is where most crops thrive. Values above 85% risk root rot and anaerobic conditions.
              Watch for sharp drops after dry periods as early-warning irrigation triggers.
              <strong style="color:#22c55e">Y-axis: % Volumetric Water Content (mapped from sensor)</strong>
            </p>
          </div>
        </div>
        <div class="chart-wrap">
          <Line :data="soilChartData" :options="soilChartOptions" />
        </div>
      </div>
 
      <!-- CORRELATION CHART -->
      <div class="chart-block">
        <div class="chart-block-header">
          <div class="chart-block-icon" style="background: rgba(251,191,36,0.12); color: #fbbf24">📊</div>
          <div>
            <h2 class="chart-block-title">Multi-Variable Overview</h2>
            <p class="chart-block-desc">
              All four variables normalised to 0–100% of their observed range so you can spot correlated movements on one chart.
              Watch how humidity and temperature often move in opposite directions (inverse correlation), and how pressure dips
              sometimes precede humidity spikes — a classic pre-storm signature.
            </p>
          </div>
        </div>
        <div class="chart-wrap">
          <Line :data="overviewChartData" :options="overviewChartOptions" />
        </div>
      </div>
 
      <!-- CONSOLE LOG -->
      <div class="console-section">
        <div class="console-header">
          <span class="console-title">⬛ Data Console</span>
          <button class="clear-btn" @click="consoleLogs = []">Clear</button>
        </div>
        <div class="console-body" ref="consoleEl">
          <div v-for="(log, i) in consoleLogs" :key="i" :class="['console-line', log.type]">
            <span class="log-time">{{ log.time }}</span>
            <span class="log-msg">{{ log.msg }}</span>
          </div>
          <div v-if="consoleLogs.length === 0" class="console-empty">Waiting for data…</div>
        </div>
      </div>
    </div>
  </div>
</template>
 
<script setup>
import { ref, computed, onMounted, watch, nextTick } from 'vue'
import { useMqttStore } from '@/stores/mqttStore'
import { Line } from 'vue-chartjs'
import {
  Chart as ChartJS, CategoryScale, LinearScale, PointElement,
  LineElement, Title, Tooltip, Legend, Filler
} from 'chart.js'
 
ChartJS.register(CategoryScale, LinearScale, PointElement, LineElement, Title, Tooltip, Legend, Filler)
 
const store = useMqttStore()
const selectedRange = ref('1h')
const rangeData = ref([])
const loading = ref(false)
const consoleLogs = ref([])
const consoleEl = ref(null)
 
const timeOptions = [
  { value: '1h', label: '1H' },
  { value: '6h', label: '6H' },
  { value: '24h', label: '24H' },
  { value: '7d', label: '7D' }
]
 
const selectedRangeLabel = computed(() => timeOptions.find(o => o.value === selectedRange.value)?.label + ' window')
 
function log(msg, type = 'info') {
  consoleLogs.value.push({
    time: new Date().toLocaleTimeString(),
    msg,
    type
  })
  if (consoleLogs.value.length > 100) consoleLogs.value.shift()
  nextTick(() => {
    if (consoleEl.value) consoleEl.value.scrollTop = consoleEl.value.scrollHeight
  })
}
 
async function loadRange(range) {
  selectedRange.value = range
  loading.value = true
  log(`Fetching ${range} data...`, 'info')
  const now = Math.floor(Date.now() / 1000)
  const durations = { '1h': 3600, '6h': 21600, '24h': 86400, '7d': 604800 }
  const start = now - durations[range]
  try {
    const data = await store.fetchRange(start, now)
    if (data && data.length > 0) {
      rangeData.value = data
      log(`Received ${data.length} records. Range: ${new Date(start * 1000).toLocaleString()} → now`, 'success')
    } else {
      rangeData.value = store.history.map(d => ({ ...d, timestamp: new Date(d.timestamp).toISOString() }))
      log(`API returned empty — using live buffer (${rangeData.value.length} pts)`, 'warn')
    }
  } catch (e) {
    rangeData.value = store.history.map(d => ({ ...d, timestamp: new Date(d.timestamp).toISOString() }))
    log(`Fetch error: ${e.message} — using live buffer`, 'error')
  }
  loading.value = false
}
 
// Watch live store updates to append to console
watch(() => store.latestReading.temperature, (v) => {
  if (v !== 0) log(`Live reading → T:${v.toFixed(1)}°C H:${store.latestReading.humidity.toFixed(0)}% P:${store.latestReading.pressure.toFixed(1)}hPa SM:${store.latestReading.soilMoisture.toFixed(0)}%`, 'data')
})
 
// Helpers
function parseTs(d) {
  if (!d.timestamp) return Date.now()
  return typeof d.timestamp === 'number' ? d.timestamp : new Date(d.timestamp).getTime()
}
function getField(d, field) { return d[field] ?? 0 }
 
const labels = computed(() =>
  rangeData.value.map(d => new Date(parseTs(d)).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }))
)
 
const movAvg = (arr, w = 5) => arr.map((_, i) => {
  const sl = arr.slice(Math.max(0, i - w + 1), i + 1)
  return sl.reduce((a, b) => a + b, 0) / sl.length
})
 
const baseLineOptions = (yLabel, color) => ({
  responsive: true,
  maintainAspectRatio: false,
  animation: { duration: 400 },
  interaction: { mode: 'index', intersect: false },
  plugins: {
    legend: {
      display: true,
      labels: { color: '#64748b', font: { family: 'monospace', size: 11 }, boxWidth: 20 }
    },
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
      ticks: { color: '#64748b', maxTicksLimit: 10, font: { family: 'monospace', size: 10 } },
      grid: { color: 'rgba(51,65,85,0.3)' }
    },
    y: {
      title: { display: true, text: yLabel, color: '#475569', font: { family: 'monospace', size: 11 } },
      ticks: { color: '#64748b', font: { family: 'monospace', size: 11 } },
      grid: { color: 'rgba(51,65,85,0.3)' }
    }
  }
})
 
// Temperature Chart
const tempChartData = computed(() => {
  const temps = rangeData.value.map(d => store.useFahrenheit ? getField(d, 'temperature') * 9/5 + 32 : getField(d, 'temperature'))
  const his = rangeData.value.map(d => store.useFahrenheit ? getField(d, 'heatIndex') * 9/5 + 32 : getField(d, 'heatIndex'))
  return {
    labels: labels.value,
    datasets: [
      {
        label: `Temperature (${store.displayTempUnit})`,
        data: temps,
        borderColor: '#f97316',
        backgroundColor: 'rgba(249,115,22,0.08)',
        borderWidth: 2,
        fill: true,
        tension: 0.4,
        pointRadius: 0
      },
      {
        label: `Heat Index (${store.displayTempUnit})`,
        data: his,
        borderColor: '#ef4444',
        borderWidth: 1.5,
        borderDash: [5, 3],
        fill: false,
        tension: 0.4,
        pointRadius: 0
      },
      {
        label: 'Moving Avg',
        data: movAvg(temps),
        borderColor: '#fbbf24',
        borderWidth: 1,
        borderDash: [3, 3],
        fill: false,
        tension: 0.4,
        pointRadius: 0
      }
    ]
  }
})
const tempChartOptions = computed(() => baseLineOptions(`Temperature (${store.displayTempUnit})`, '#f97316'))
 
// Humidity Chart
const humChartData = computed(() => {
  const hums = rangeData.value.map(d => getField(d, 'humidity'))
  return {
    labels: labels.value,
    datasets: [
      {
        label: 'Humidity (%)',
        data: hums,
        borderColor: '#38bdf8',
        backgroundColor: 'rgba(56,189,248,0.08)',
        borderWidth: 2,
        fill: true,
        tension: 0.4,
        pointRadius: 0
      },
      {
        label: 'Comfort High (70%)',
        data: Array(hums.length).fill(70),
        borderColor: 'rgba(249,115,22,0.4)',
        borderWidth: 1,
        borderDash: [4, 4],
        pointRadius: 0,
        fill: false
      },
      {
        label: 'Comfort Low (40%)',
        data: Array(hums.length).fill(40),
        borderColor: 'rgba(34,197,94,0.4)',
        borderWidth: 1,
        borderDash: [4, 4],
        pointRadius: 0,
        fill: false
      }
    ]
  }
})
const humChartOptions = computed(() => ({ ...baseLineOptions('Relative Humidity (%)', '#38bdf8'), scales: { ...baseLineOptions('% RH', '#38bdf8').scales, y: { ...baseLineOptions('% RH', '#38bdf8').scales.y, min: 0, max: 100 } } }))
 
// Pressure Chart
const presChartData = computed(() => {
  const pres = rangeData.value.map(d => getField(d, 'pressure'))
  return {
    labels: labels.value,
    datasets: [
      {
        label: 'Pressure (hPa)',
        data: pres,
        borderColor: '#a78bfa',
        backgroundColor: 'rgba(167,139,250,0.08)',
        borderWidth: 2,
        fill: true,
        tension: 0.4,
        pointRadius: 0
      },
      {
        label: 'Std Atmosphere (1013 hPa)',
        data: Array(pres.length).fill(1013.25),
        borderColor: 'rgba(148,163,184,0.35)',
        borderWidth: 1,
        borderDash: [6, 3],
        pointRadius: 0,
        fill: false
      }
    ]
  }
})
const presChartOptions = baseLineOptions('Pressure (hPa)', '#a78bfa')
 
// Soil Chart
const soilChartData = computed(() => {
  const soil = rangeData.value.map(d => getField(d, 'soilMoisture'))
  return {
    labels: labels.value,
    datasets: [
      {
        label: 'Soil Moisture (%)',
        data: soil,
        borderColor: '#22c55e',
        backgroundColor: 'rgba(34,197,94,0.08)',
        borderWidth: 2,
        fill: true,
        tension: 0.4,
        pointRadius: 0
      },
      {
        label: 'Optimal Min (45%)',
        data: Array(soil.length).fill(45),
        borderColor: 'rgba(34,197,94,0.35)',
        borderWidth: 1,
        borderDash: [4, 4],
        pointRadius: 0,
        fill: false
      },
      {
        label: 'Critical Dry (25%)',
        data: Array(soil.length).fill(25),
        borderColor: 'rgba(239,68,68,0.4)',
        borderWidth: 1,
        borderDash: [4, 4],
        pointRadius: 0,
        fill: false
      }
    ]
  }
})
const soilChartOptions = computed(() => ({ ...baseLineOptions('Soil Moisture (%)', '#22c55e'), scales: { ...baseLineOptions('% SM', '#22c55e').scales, y: { ...baseLineOptions('% SM', '#22c55e').scales.y, min: 0, max: 100 } } }))
 
// Overview normalized chart
const overviewChartData = computed(() => {
  if (rangeData.value.length === 0) return { labels: [], datasets: [] }
  const fields = ['temperature', 'humidity', 'pressure', 'soilMoisture']
  const colors = ['#f97316', '#38bdf8', '#a78bfa', '#22c55e']
  const names = ['Temperature', 'Humidity', 'Pressure', 'Soil Moisture']
 
  const datasets = fields.map((f, i) => {
    const vals = rangeData.value.map(d => getField(d, f))
    const mn = Math.min(...vals), mx = Math.max(...vals)
    const normed = vals.map(v => mx === mn ? 50 : ((v - mn) / (mx - mn)) * 100)
    return {
      label: names[i],
      data: normed,
      borderColor: colors[i],
      borderWidth: 1.8,
      fill: false,
      tension: 0.4,
      pointRadius: 0
    }
  })
  return { labels: labels.value, datasets }
})
const overviewChartOptions = baseLineOptions('Normalised (0–100%)', '#fff')
 
// Stats summary
const statsSummary = computed(() => {
  if (rangeData.value.length === 0) return []
  const calc = (field) => {
    const vals = rangeData.value.map(d => getField(d, field)).filter(v => v !== null && !isNaN(v))
    if (!vals.length) return { min: 0, max: 0, avg: 0 }
    return { min: Math.min(...vals), max: Math.max(...vals), avg: vals.reduce((a, b) => a + b, 0) / vals.length }
  }
  const t = calc('temperature')
  const h = calc('humidity')
  const p = calc('pressure')
  const s = calc('soilMoisture')
 
  const tf = store.useFahrenheit
  const tc = v => tf ? (v * 9/5 + 32).toFixed(1) + '°F' : v.toFixed(1) + '°C'
 
  return [
    {
      label: 'Temperature', icon: '🌡️', color: '#f97316',
      min: tc(t.min), avg: tc(t.avg), max: tc(t.max),
      range: Math.min(((t.max - t.min) / 20) * 100, 100)
    },
    {
      label: 'Humidity', icon: '💧', color: '#38bdf8',
      min: h.min.toFixed(0) + '%', avg: h.avg.toFixed(0) + '%', max: h.max.toFixed(0) + '%',
      range: h.max - h.min
    },
    {
      label: 'Pressure', icon: '🌀', color: '#a78bfa',
      min: p.min.toFixed(1) + ' hPa', avg: p.avg.toFixed(1) + ' hPa', max: p.max.toFixed(1) + ' hPa',
      range: Math.min(((p.max - p.min) / 30) * 100, 100)
    },
    {
      label: 'Soil Moisture', icon: '🌱', color: '#22c55e',
      min: s.min.toFixed(0) + '%', avg: s.avg.toFixed(0) + '%', max: s.max.toFixed(0) + '%',
      range: s.max - s.min
    }
  ]
})
 
const tempInsight = computed(() => {
  if (rangeData.value.length < 2) return null
  const last = rangeData.value[rangeData.value.length - 1]
  const first = rangeData.value[0]
  const diff = getField(last, 'temperature') - getField(first, 'temperature')
  if (Math.abs(diff) < 0.5) return 'Temperature has remained stable across this period.'
  return diff > 0
    ? `Temperature increased by ${diff.toFixed(1)}°C over this period — a warming trend.`
    : `Temperature dropped by ${Math.abs(diff).toFixed(1)}°C over this period — a cooling trend.`
})
 
onMounted(() => {
  store.initMqtt()
  loadRange('1h')
  store.startAutoRefresh(5000)
  log('Analytics Hub initialised', 'info')
})
</script>
 
<style scoped>
.graph-root {
  min-height: 100vh;
  background: #020617;
  font-family: 'DM Mono', 'Fira Code', monospace;
}
.graph-content {
  padding: 28px 32px 60px;
  max-width: 1400px;
  margin: 0 auto;
}
 
/* PAGE HEADER */
.page-header {
  display: flex;
  justify-content: space-between;
  align-items: flex-end;
  margin-bottom: 28px;
  padding-bottom: 20px;
  border-bottom: 1px solid rgba(56,189,248,0.12);
}
.page-title { font-size: 36px; font-weight: 800; color: #f1f5f9; margin: 0 0 4px; }
.accent { color: #38bdf8; }
.page-subtitle { color: #475569; font-size: 13px; margin: 0; }
.header-controls { display: flex; gap: 12px; align-items: center; }
.time-selector { display: flex; gap: 4px; background: rgba(15,23,42,0.8); border: 1px solid rgba(51,65,85,0.6); border-radius: 10px; padding: 4px; }
.time-btn {
  padding: 6px 14px;
  border: none;
  background: transparent;
  color: #475569;
  font-size: 12px;
  font-family: monospace;
  border-radius: 7px;
  cursor: pointer;
  transition: all 0.2s;
  font-weight: 600;
  letter-spacing: 1px;
}
.time-btn.active { background: #1e3a5f; color: #38bdf8; }
.time-btn:hover:not(.active) { color: #94a3b8; }
.refresh-btn {
  padding: 8px 16px;
  background: rgba(56,189,248,0.1);
  border: 1px solid rgba(56,189,248,0.25);
  color: #38bdf8;
  border-radius: 9px;
  cursor: pointer;
  font-size: 12px;
  font-family: monospace;
  display: flex;
  align-items: center;
  gap: 6px;
  transition: all 0.2s;
}
.refresh-btn:hover { background: rgba(56,189,248,0.18); }
.spinning { animation: spin 1s linear infinite; display: inline-block; }
@keyframes spin { to { transform: rotate(360deg); } }
 
/* LOADING BAR */
.loading-bar {
  height: 3px;
  background: rgba(56,189,248,0.1);
  border-radius: 3px;
  margin-bottom: 20px;
  overflow: hidden;
}
.loading-fill {
  height: 100%;
  width: 60%;
  background: linear-gradient(90deg, #38bdf8, #818cf8);
  border-radius: 3px;
  animation: loadSlide 1.2s ease-in-out infinite;
}
@keyframes loadSlide {
  0% { transform: translateX(-100%); }
  100% { transform: translateX(250%); }
}
 
/* STATS TABLE */
.stats-table-section {
  background: rgba(15,23,42,0.85);
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 16px;
  padding: 24px;
  margin-bottom: 24px;
}
.section-title { font-size: 18px; color: #e2e8f0; margin: 0 0 4px; font-weight: 700; }
.section-desc { font-size: 12px; color: #475569; margin: 0 0 20px; }
.stats-grid { display: flex; flex-direction: column; gap: 12px; }
.stat-row {
  display: grid;
  grid-template-columns: 28px 140px 1fr 1fr 1fr 2fr;
  align-items: center;
  gap: 12px;
  padding: 10px 12px;
  background: rgba(30,41,59,0.5);
  border-radius: 10px;
  border: 1px solid rgba(51,65,85,0.4);
}
.stat-icon { font-size: 16px; }
.stat-name { font-size: 12px; color: #94a3b8; font-weight: 600; letter-spacing: 0.5px; }
.stat-min, .stat-avg, .stat-max { display: flex; align-items: center; gap: 6px; font-size: 12px; color: #e2e8f0; }
.stat-tag {
  font-size: 9px;
  padding: 2px 6px;
  border-radius: 4px;
  font-weight: 700;
  letter-spacing: 1px;
}
.stat-tag.down { background: rgba(239,68,68,0.15); color: #ef4444; }
.stat-tag.avg { background: rgba(148,163,184,0.12); color: #94a3b8; }
.stat-tag.up { background: rgba(34,197,94,0.15); color: #22c55e; }
.stat-bar-bg { height: 6px; background: rgba(51,65,85,0.5); border-radius: 6px; overflow: hidden; }
.stat-bar-fill { height: 100%; border-radius: 6px; transition: width 0.8s ease; min-width: 4px; }
 
/* CHART BLOCKS */
.chart-block {
  background: rgba(15,23,42,0.85);
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 16px;
  padding: 24px;
  margin-bottom: 20px;
  backdrop-filter: blur(10px);
}
.chart-block-header {
  display: flex;
  gap: 16px;
  align-items: flex-start;
  margin-bottom: 20px;
}
.chart-block-icon {
  width: 44px; height: 44px;
  border-radius: 12px;
  display: flex;
  align-items: center;
  justify-content: center;
  font-size: 22px;
  flex-shrink: 0;
}
.chart-block-title { font-size: 17px; color: #e2e8f0; margin: 0 0 6px; font-weight: 700; }
.chart-block-desc { font-size: 12px; color: #475569; line-height: 1.6; margin: 0; }
.chart-wrap { height: 280px; }
.chart-insight {
  margin-top: 12px;
  padding: 10px 14px;
  background: rgba(56,189,248,0.06);
  border: 1px solid rgba(56,189,248,0.15);
  border-radius: 8px;
  font-size: 12px;
  color: #64748b;
  display: flex;
  gap: 8px;
  align-items: center;
}
.insight-icon { font-size: 14px; }
 
/* CONSOLE */
.console-section {
  background: #020617;
  border: 1px solid rgba(51,65,85,0.5);
  border-radius: 16px;
  overflow: hidden;
  margin-top: 8px;
}
.console-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 12px 16px;
  background: rgba(15,23,42,0.9);
  border-bottom: 1px solid rgba(51,65,85,0.4);
}
.console-title { font-size: 12px; color: #475569; letter-spacing: 1px; font-weight: 600; }
.clear-btn {
  background: transparent;
  border: 1px solid rgba(51,65,85,0.5);
  color: #475569;
  padding: 4px 10px;
  border-radius: 6px;
  font-size: 11px;
  cursor: pointer;
  font-family: monospace;
}
.console-body {
  padding: 12px;
  height: 180px;
  overflow-y: auto;
  font-family: 'Fira Code', monospace;
  font-size: 11px;
}
.console-line { display: flex; gap: 12px; padding: 2px 0; }
.log-time { color: #334155; flex-shrink: 0; }
.console-line.info .log-msg { color: #475569; }
.console-line.success .log-msg { color: #22c55e; }
.console-line.warn .log-msg { color: #fbbf24; }
.console-line.error .log-msg { color: #ef4444; }
.console-line.data .log-msg { color: #38bdf8; }
.console-empty { color: #1e293b; font-size: 12px; padding: 20px; text-align: center; }
 
@media (max-width: 900px) {
  .page-header { flex-direction: column; align-items: flex-start; gap: 16px; }
  .stat-row { grid-template-columns: 28px 1fr 1fr 1fr; }
  .stat-bar-wrap { display: none; }
  .graph-content { padding: 16px; }
}
</style>