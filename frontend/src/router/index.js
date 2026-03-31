import { createRouter, createWebHistory } from 'vue-router'
import Home from '@/views/Home.vue'
import Graph from '@/views/Graph.vue'
import Advisory from '@/views/Advisory.vue'

const routes = [
  {
    path: '/',
    name: 'Dashboard',
    component: Home
  },
  {
    path: '/graph',
    name: 'Analytics',
    component: Graph
  },
  {
    path: '/advisory',
    name: 'Advisory',
    component: Advisory
  }
]

const router = createRouter({
  history: createWebHistory(),
  routes
})

export default router