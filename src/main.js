// c:\Users\ryanc\OneDrive\Desktop\VigiLERT\src\main.js

import { createApp } from 'vue';
import { createPinia } from 'pinia';
import App from './App.vue';
import router from './router';
import { useAuthStore } from './stores/auth';
import './index.css';

// 🔹 Leaflet Imports
import 'leaflet/dist/leaflet.css';
import * as L from 'leaflet';
window.L = L; 

// PWA Service Worker — auto-activate new deployments immediately so mobile/simulator views never serve stale UI
import { registerSW } from 'virtual:pwa-register';

const updateSW = registerSW({
  scope: '/',
  immediate: true,
  onNeedRefresh() {
    updateSW(true);
  },
  onOfflineReady() {
    console.log('The app is ready to work offline.');
  },
});

const app = createApp(App);
const pinia = createPinia();
app.use(pinia);
app.use(router);

// Initialize auth store
const authStore = useAuthStore();
authStore.init();

app.mount('#app');