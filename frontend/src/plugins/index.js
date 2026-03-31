/**
 * plugins/index.js
 */

// Plugins
import vuetify from './vuetify'
import { createPinia } from 'pinia'
import piniaPluginPersistedstate from "pinia-plugin-persistedstate"
import router from '../router' // Ensure this matches your folder structure

const pinia = createPinia()
pinia.use(piniaPluginPersistedstate)

export function registerPlugins (app) {
  app
    .use(vuetify)
    .use(router)
    .use(pinia)
}