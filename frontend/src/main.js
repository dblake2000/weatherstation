import { createApp } from 'vue'
import App from './App.vue'

// Import the registration function from your plugins folder
import { registerPlugins } from '@/plugins'

const app = createApp(App)

// This one line handles Vuetify, Router, and Pinia based on your plugins/index.js
registerPlugins(app)

app.mount('#app')