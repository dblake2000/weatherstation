<template>
  <v-app theme="dark" style="background:#020617;">
    <!-- SIDEBAR -->
    <v-navigation-drawer
      v-model="drawer"
      permanent
      :width="220"
      style="background: #0a0f1e; border-right: 1px solid rgba(56,189,248,0.08);"
    >
      <!-- LOGO -->
      <div class="nav-logo">
        <div class="logo-icon">
          <span class="logo-pulse"></span>
          <span class="logo-glyph">⬡</span>
        </div>
        <div class="logo-text">
          <span class="logo-main">Metro</span><span class="logo-accent">Metrics</span>
          <span class="logo-sub">ENV STATION</span>
        </div>
      </div>
 
      <div class="nav-divider"></div>
 
      <!-- NAV ITEMS -->
      <div class="nav-links">
        <router-link
          v-for="item in navItems"
          :key="item.path"
          :to="item.path"
          class="nav-link"
          :class="{ 'nav-active': $route.path === item.path }"
        >
          <span class="nav-icon">{{ item.icon }}</span>
          <span class="nav-label">{{ item.label }}</span>
          <span class="nav-arrow" v-if="$route.path === item.path">›</span>
        </router-link>
      </div>
 
      <!-- SIDEBAR FOOTER -->
      <div class="nav-footer">
        <div class="nav-divider"></div>
        <div class="connection-status">
          <span class="status-dot" :class="store.isConnected ? 'online' : 'offline'"></span>
          <span class="status-label">{{ store.isConnected ? 'Sensor Live' : 'Sensor Offline' }}</span>
        </div>
        <div class="last-update" v-if="store.lastUpdated">
          Updated {{ store.lastUpdated.toLocaleTimeString() }}
        </div>
        <div class="unit-row">
          <button class="mini-toggle" @click="store.toggleUnit()">
            {{ store.useFahrenheit ? '°F mode' : '°C mode' }}
          </button>
        </div>
      </div>
    </v-navigation-drawer>
 
    <!-- APP BAR -->
    <v-app-bar flat style="background: rgba(10,15,30,0.95); border-bottom: 1px solid rgba(56,189,248,0.08); backdrop-filter: blur(12px);">
      <v-app-bar-title>
        <div class="appbar-title">
          <span class="appbar-route">{{ currentRouteLabel }}</span>
          <span class="appbar-breadcrumb">UWI Mona Weather Station</span>
        </div>
      </v-app-bar-title>
      <template #append>
        <div class="appbar-right">
          <div class="live-badge" :class="store.isConnected ? 'live-on' : 'live-off'">
            <span class="live-dot"></span>
            {{ store.isConnected ? 'LIVE' : 'OFFLINE' }}
          </div>
          <div class="appbar-temp" v-if="store.latestReading.temperature !== 0">
            {{ store.displayTemp }}{{ store.displayTempUnit }}
          </div>
        </div>
      </template>
    </v-app-bar>
 
    <!-- MAIN -->
    <v-main style="background:#020617;">
      <router-view v-slot="{ Component }">
        <transition name="page-fade" mode="out-in">
          <component :is="Component" />
        </transition>
      </router-view>
    </v-main>
  </v-app>
</template>
 
<script setup>
import { ref, computed } from 'vue'
import { useRoute } from 'vue-router'
import { useMqttStore } from '@/stores/mqttStore'
 
const store = useMqttStore()
const drawer = ref(true)
const route = useRoute()
 
const navItems = [
  { path: '/', label: 'Dashboard', icon: '⬡' },
  { path: '/graph', label: 'Analytics', icon: '◈' },
  { path: '/advisory', label: 'Advisory', icon: '◉' }
]
 
const currentRouteLabel = computed(() => {
  return navItems.find(n => n.path === route.path)?.label ?? 'Metro Metrics'
})
</script>
 
<style>
/* GLOBAL */
* { box-sizing: border-box; }
body { margin: 0; background: #020617 !important; }
 
@import url('https://fonts.googleapis.com/css2?family=DM+Mono:wght@300;400;500&family=Space+Grotesk:wght@400;600;700;800&display=swap');
 
.page-fade-enter-active, .page-fade-leave-active { transition: opacity 0.25s ease, transform 0.25s ease; }
.page-fade-enter-from { opacity: 0; transform: translateY(8px); }
.page-fade-leave-to { opacity: 0; transform: translateY(-8px); }
 
/* NAV LOGO */
.nav-logo {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 22px 18px 16px;
}
.logo-icon {
  width: 36px; height: 36px;
  border-radius: 10px;
  background: rgba(56,189,248,0.08);
  border: 1px solid rgba(56,189,248,0.2);
  display: flex;
  align-items: center;
  justify-content: center;
  position: relative;
  flex-shrink: 0;
}
.logo-pulse {
  position: absolute;
  inset: -3px;
  border-radius: 13px;
  border: 1px solid rgba(56,189,248,0.3);
  animation: logoPulse 2.5s infinite;
}
@keyframes logoPulse {
  0%, 100% { transform: scale(1); opacity: 0.5; }
  50% { transform: scale(1.15); opacity: 0; }
}
.logo-glyph { font-size: 18px; color: #38bdf8; z-index: 1; }
.logo-text { display: flex; flex-direction: column; gap: 1px; }
.logo-main { font-size: 16px; font-weight: 800; color: #f1f5f9; font-family: 'Space Grotesk', sans-serif; line-height: 1; }
.logo-accent { color: #38bdf8; font-family: 'Space Grotesk', sans-serif; font-weight: 800; }
.logo-sub { font-size: 9px; color: #334155; letter-spacing: 2px; font-family: 'DM Mono', monospace; }
 
.nav-divider { height: 1px; background: rgba(51,65,85,0.4); margin: 8px 16px; }
 
/* NAV LINKS */
.nav-links { padding: 8px 10px; display: flex; flex-direction: column; gap: 4px; }
.nav-link {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 10px 12px;
  border-radius: 10px;
  text-decoration: none;
  color: #475569;
  font-size: 13px;
  font-family: 'DM Mono', monospace;
  transition: all 0.2s;
  position: relative;
}
.nav-link:hover { background: rgba(56,189,248,0.06); color: #94a3b8; }
.nav-link.nav-active {
  background: rgba(56,189,248,0.1);
  color: #38bdf8;
  border: 1px solid rgba(56,189,248,0.15);
}
.nav-icon { font-size: 16px; width: 20px; text-align: center; }
.nav-label { flex: 1; font-weight: 500; }
.nav-arrow { font-size: 16px; color: #38bdf8; }
 
/* NAV FOOTER */
.nav-footer { margin-top: auto; padding: 12px 16px 20px; }
.connection-status { display: flex; align-items: center; gap: 8px; padding: 8px 0; }
.status-dot {
  width: 7px; height: 7px;
  border-radius: 50%;
}
.status-dot.online { background: #22c55e; box-shadow: 0 0 6px #22c55e; animation: blink 1.4s infinite; }
.status-dot.offline { background: #ef4444; }
@keyframes blink { 0%, 100% { opacity: 1; } 50% { opacity: 0.3; } }
.status-label { font-size: 11px; color: #475569; font-family: 'DM Mono', monospace; }
.last-update { font-size: 10px; color: #1e293b; padding: 2px 0 8px; font-family: 'DM Mono', monospace; }
.unit-row { margin-top: 4px; }
.mini-toggle {
  background: rgba(56,189,248,0.07);
  border: 1px solid rgba(56,189,248,0.15);
  color: #334155;
  padding: 5px 12px;
  border-radius: 7px;
  font-size: 11px;
  cursor: pointer;
  font-family: 'DM Mono', monospace;
  transition: all 0.2s;
  width: 100%;
}
.mini-toggle:hover { border-color: rgba(56,189,248,0.3); color: #38bdf8; }
 
/* APP BAR */
.appbar-title { display: flex; flex-direction: column; gap: 1px; }
.appbar-route { font-size: 15px; font-weight: 700; color: #e2e8f0; font-family: 'Space Grotesk', sans-serif; }
.appbar-breadcrumb { font-size: 10px; color: #334155; letter-spacing: 1px; font-family: 'DM Mono', monospace; }
.appbar-right { display: flex; align-items: center; gap: 14px; padding-right: 20px; }
.live-badge {
  font-size: 10px;
  font-weight: 700;
  letter-spacing: 1.5px;
  padding: 4px 12px;
  border-radius: 100px;
  display: flex;
  align-items: center;
  gap: 6px;
  font-family: 'DM Mono', monospace;
}
.live-on { background: rgba(34,197,94,0.1); border: 1px solid rgba(34,197,94,0.25); color: #22c55e; }
.live-off { background: rgba(239,68,68,0.1); border: 1px solid rgba(239,68,68,0.25); color: #ef4444; }
.live-dot {
  width: 6px; height: 6px;
  border-radius: 50%;
  background: currentColor;
  animation: blink 1.4s infinite;
}
.appbar-temp { font-size: 16px; font-weight: 800; color: #f97316; font-family: 'DM Mono', monospace; }
 
/* Vuetify overrides */
.v-navigation-drawer__content { display: flex; flex-direction: column; height: 100%; }
</style>