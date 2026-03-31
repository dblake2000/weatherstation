// Styles
import '@mdi/font/css/materialdesignicons.css'
import 'vuetify/styles'

// Composables
import { createVuetify } from 'vuetify'

// https://vuetifyjs.com/en/introduction/why-vuetify/#feature-guides
export default createVuetify({
  theme: {
    defaultTheme: 'light',
    themes: {
      light: {
        colors: {
          primary: '#1E3A8A',    // Deep Navy Blue (Matches your HTML nav)
          secondary: '#3B82F6',  // Bright Blue (For charts/highlights)
          accent: '#10B981',     // Emerald Green (For Soil Moisture/Online status)
          background: '#F8FAFC', // Light Slate Gray background
          surface: '#FFFFFF',    // White card surfaces
          error: '#EF4444',      // Red for "Connection Lost"
          info: '#3B82F6',
          success: '#22C55E',
          warning: '#F59E0B',
        },
      },
      dark: {
        colors: {
          primary: '#3B82F6',
          background: '#0F172A', // Dark Navy
          surface: '#1E293B',    // Slate cards
        }
      }
    },
  },
  defaults: {
    VCard: {
      elevation: 2,
      rounded: 'xl', // Makes all cards have those nice rounded creative corners
    },
    VBtn: {
      rounded: 'lg',
      textTransform: 'none', // Stops buttons from being all-caps by default
    },
  },
})