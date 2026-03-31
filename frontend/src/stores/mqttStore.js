import { defineStore } from 'pinia'
import mqtt from 'mqtt'

export const useMqttStore = defineStore('mqtt', {
  state: () => ({
    latestReading: {
      temperature: 0,
      humidity: 0,
      pressure: 0,
      soilMoisture: 0,
      altitude: 0,
      heatIndex: 0,
      timestamp: null
    },
    previousReading: null,
    history: [],
    dailyStats: {
      temperature: { min: null, max: null, avg: null },
      humidity: { min: null, max: null, avg: null },
      pressure: { min: null, max: null, avg: null },
      soilMoisture: { min: null, max: null, avg: null }
    },
    isConnected: false,
    client: null,
    useFahrenheit: false,
    refreshInterval: null,
    lastUpdated: null,
    connectionAttempts: 0
  }),

  getters: {
    displayTemp: (state) => {
      const t = state.latestReading.temperature
      if (state.useFahrenheit) return ((t * 9/5) + 32).toFixed(1)
      return t.toFixed(1)
    },
    displayTempUnit: (state) => state.useFahrenheit ? '°F' : '°C',
    displayHeatIndex: (state) => {
      const hi = state.latestReading.heatIndex
      if (state.useFahrenheit) return ((hi * 9/5) + 32).toFixed(1)
      return hi.toFixed(1)
    },

    trend: (state) => {
      if (!state.previousReading) return { temperature: 'stable', humidity: 'stable', pressure: 'stable', soilMoisture: 'stable' }
      const vars = ['temperature', 'humidity', 'pressure', 'soilMoisture']
      const result = {}
      vars.forEach(v => {
        const diff = state.latestReading[v] - state.previousReading[v]
        if (Math.abs(diff) < 0.2) result[v] = 'stable'
        else result[v] = diff > 0 ? 'up' : 'down'
      })
      return result
    },

    movingAverage: (state) => {
      const window = 5
      return state.history.map((_, i) => {
        const slice = state.history.slice(Math.max(0, i - window + 1), i + 1)
        return slice.reduce((sum, d) => sum + d.temperature, 0) / slice.length
      })
    },

    soilStatus: (state) => {
      const s = state.latestReading.soilMoisture
      if (s < 25) return { label: 'Critical Dry', color: '#ef4444', icon: 'mdi-alert-circle' }
      if (s < 45) return { label: 'Needs Water', color: '#f97316', icon: 'mdi-water-off' }
      if (s < 70) return { label: 'Optimal', color: '#22c55e', icon: 'mdi-check-circle' }
      return { label: 'Saturated', color: '#3b82f6', icon: 'mdi-water' }
    },

    heatStress: (state) => {
      const hi = state.latestReading.heatIndex
      if (hi < 27) return { label: 'Comfortable', color: '#22c55e' }
      if (hi < 32) return { label: 'Caution', color: '#eab308' }
      if (hi < 38) return { label: 'Extreme Caution', color: '#f97316' }
      if (hi < 46) return { label: 'Danger', color: '#ef4444' }
      return { label: 'Extreme Danger', color: '#7c3aed' }
    }
  },

  actions: {
    initMqtt() {
      if (this.client) return
      try {
        this.client = mqtt.connect('ws://localhost:9001')
        this.client.on('connect', () => {
          this.isConnected = true
          this.connectionAttempts = 0
          console.log('MQTT Connected')
          this.client.subscribe('weather/station/data')
        })
        this.client.on('message', (topic, message) => {
          const data = JSON.parse(message.toString())
          this.previousReading = { ...this.latestReading }
          this.latestReading = { ...data, timestamp: new Date().getTime() }
          this.lastUpdated = new Date()
          this.history.push({ ...this.latestReading })
          if (this.history.length > 120) this.history.shift()
          this.computeDailyStats()
        })
        this.client.on('error', () => { this.isConnected = false })
        this.client.on('close', () => { this.isConnected = false })
      } catch (err) {
        console.error('MQTT init failed:', err)
        this.isConnected = false
      }
    },

    startAutoRefresh(intervalMs = 5000) {
      if (this.refreshInterval) clearInterval(this.refreshInterval)
      this.refreshInterval = setInterval(() => {
        this.fetchLatest()
      }, intervalMs)
    },

    stopAutoRefresh() {
      if (this.refreshInterval) {
        clearInterval(this.refreshInterval)
        this.refreshInterval = null
      }
    },

    async fetchLatest() {
      try {
        const now = Math.floor(Date.now() / 1000)
        const start = now - 3600
        const res = await fetch(`/api/climo/get/${start}/${now}`)
        if (!res.ok) throw new Error('API error')
        const json = await res.json()
        if (json.data && json.data.length > 0) {
          const latest = json.data[json.data.length - 1]
          this.previousReading = { ...this.latestReading }
          this.latestReading = {
            temperature: latest.temperature ?? 0,
            humidity: latest.humidity ?? 0,
            pressure: latest.pressure ?? 0,
            soilMoisture: latest.soilMoisture ?? 0,
            altitude: latest.altitude ?? 0,
            heatIndex: latest.heatIndex ?? 0,
            timestamp: latest.timestamp ? new Date(latest.timestamp).getTime() : Date.now()
          }
          this.lastUpdated = new Date()
          // Merge into history (avoid duplication)
          const newPoints = json.data.map(d => ({
            temperature: d.temperature ?? 0,
            humidity: d.humidity ?? 0,
            pressure: d.pressure ?? 0,
            soilMoisture: d.soilMoisture ?? 0,
            altitude: d.altitude ?? 0,
            heatIndex: d.heatIndex ?? 0,
            timestamp: d.timestamp ? new Date(d.timestamp).getTime() : Date.now()
          }))
          this.history = newPoints.slice(-120)
          this.computeDailyStats()
        }
      } catch (err) {
        console.warn('Fetch latest failed:', err)
      }
    },

    async fetchRange(start, end) {
      try {
        const res = await fetch(`/api/climo/get/${start}/${end}`)
        if (!res.ok) throw new Error('API error')
        const json = await res.json()
        return json.data || []
      } catch (err) {
        console.warn('Fetch range failed:', err)
        return []
      }
    },

    computeDailyStats() {
      const vars = ['temperature', 'humidity', 'pressure', 'soilMoisture']
      const today = new Date()
      today.setHours(0, 0, 0, 0)
      const todayTs = today.getTime()

      const todayData = this.history.filter(d => d.timestamp >= todayTs)
      if (todayData.length === 0) return

      vars.forEach(v => {
        const vals = todayData.map(d => d[v]).filter(x => x !== null && !isNaN(x))
        if (vals.length === 0) return
        this.dailyStats[v] = {
          min: Math.min(...vals),
          max: Math.max(...vals),
          avg: vals.reduce((a, b) => a + b, 0) / vals.length
        }
      })
    },

    toggleUnit() {
      this.useFahrenheit = !this.useFahrenheit
    }
  }
})