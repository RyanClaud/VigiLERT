<template>
  <div class="space-y-4">

    <!-- Info Bar -->
    <div class="bg-gradient-to-r from-[#3D52A0]/10 to-[#7091E6]/10 rounded-2xl p-4 border border-[#7091E6]/20">
      <div class="flex flex-col md:flex-row items-start md:items-center justify-between gap-4">
        <!-- Location Info -->
        <div class="flex items-start gap-3 flex-1">
          <div class="bg-gradient-to-br from-[#7091E6] to-[#3D52A0] p-3 rounded-xl flex-shrink-0">
            <span class="material-icons text-white text-2xl">two_wheeler</span>
          </div>
          <div class="flex-1 min-w-0">
            <h3 class="text-base font-bold text-[#3D52A0] mb-1">Rider Live Location</h3>
            <div class="flex items-start gap-2 text-sm text-gray-700 mb-1">
              <span class="material-icons text-sm flex-shrink-0 mt-0.5">place</span>
              <span class="font-medium break-words">{{ currentAddress }}</span>
            </div>
            <div class="flex items-center gap-2 text-xs text-gray-500">
              <span class="material-icons text-xs">my_location</span>
              <span class="font-mono">{{ formatLatLng(location.lat, location.lng) }}</span>
            </div>
            <div class="flex items-center gap-2 mt-1">
              <span :class="['w-2 h-2 rounded-full flex-shrink-0', location.lat ? 'bg-green-500 animate-pulse' : 'bg-red-400']"></span>
              <span class="text-xs text-gray-500">
                {{ location.lat ? 'Rider GPS Tracking Active — Real-time Motorcycle & Device GPS' : 'Connecting to rider GPS...' }}
              </span>
            </div>
          </div>
        </div>

        <!-- Action Buttons -->
        <div class="flex flex-wrap gap-2 flex-shrink-0">
          <button v-if="crashDetected && crashEvents.length > 0" @click="centerOnCrash"
            class="inline-flex items-center gap-1.5 px-4 py-2 bg-gradient-to-r from-red-600 to-rose-700 text-white text-sm font-bold rounded-xl hover:opacity-90 transition-all shadow-lg shadow-red-500/20 animate-pulse">
            <span class="material-icons text-sm">warning</span>
            Crash Site
          </button>
          <button @click="centerOnRider" :disabled="!location.lat"
            class="inline-flex items-center gap-2 px-4 py-2 bg-gradient-to-r from-[#3D52A0] to-[#7091E6] text-white text-sm font-semibold rounded-xl hover:opacity-90 transition-all shadow-lg disabled:opacity-40 disabled:cursor-not-allowed">
            <span class="material-icons text-sm">gps_fixed</span>
            Center
          </button>
          <a v-if="location.lat && location.lng"
            :href="`https://www.google.com/maps?q=${location.lat},${location.lng}`"
            target="_blank"
            class="inline-flex items-center gap-2 px-4 py-2 bg-gradient-to-r from-green-500 to-green-600 text-white text-sm font-semibold rounded-xl hover:opacity-90 transition-all shadow-lg">
            <span class="material-icons text-sm">open_in_new</span>
            Google Maps
          </a>
        </div>
      </div>
    </div>

    <!-- Speed + Satellite Info Strip -->
    <div class="grid grid-cols-3 gap-3">
      <div class="bg-white/80 backdrop-blur-sm rounded-xl p-3 border border-white/50 text-center shadow">
        <p class="text-xs text-gray-500 uppercase font-medium mb-1">Speed</p>
        <p :class="['text-xl font-black', isOverSpeed ? 'text-red-600' : 'text-[#3D52A0]']">{{ speed.toFixed(0) }}</p>
        <p class="text-xs text-gray-400">km/h</p>
      </div>
      <div class="bg-white/80 backdrop-blur-sm rounded-xl p-3 border border-white/50 text-center shadow">
        <p class="text-xs text-gray-500 uppercase font-medium mb-1">Satellites</p>
        <p class="text-xl font-black text-[#3D52A0]">{{ satellites }}</p>
        <p class="text-xs text-gray-400">connected</p>
      </div>
      <div class="bg-white/80 backdrop-blur-sm rounded-xl p-3 border border-white/50 text-center shadow">
        <p class="text-xs text-gray-500 uppercase font-medium mb-1">GPS Status</p>
        <p :class="['text-sm font-bold mt-1', location.lat ? 'text-green-600' : 'text-red-500']">
          {{ location.lat ? 'Active' : 'No Fix' }}
        </p>
        <p class="text-xs text-gray-400">{{ location.lat ? 'Live tracking' : 'Searching...' }}</p>
      </div>
    </div>

    <!-- Map Container -->
    <div class="relative rounded-2xl overflow-hidden shadow-2xl border-4 border-white/50">
      <!-- Loading overlay -->
      <div v-if="!isMapReady" class="absolute inset-0 flex items-center justify-center bg-gray-100 z-10">
        <div class="text-center">
          <div class="animate-spin rounded-full h-12 w-12 border-b-2 border-[#7091E6] mx-auto mb-3"></div>
          <p class="text-sm text-gray-600 font-medium">Loading map...</p>
        </div>
      </div>

      <!-- No GPS overlay -->
      <div v-if="isMapReady && !location.lat"
        class="absolute inset-0 flex items-center justify-center bg-black/30 z-10 backdrop-blur-sm">
        <div class="bg-white rounded-2xl p-6 text-center shadow-2xl max-w-xs mx-4">
          <span class="material-icons text-5xl text-gray-400 mb-3 block">gps_off</span>
          <p class="font-bold text-gray-700 mb-1">Waiting for GPS Fix</p>
          <p class="text-sm text-gray-500">The motorcycle GPS module is searching for satellites. Map will update automatically.</p>
        </div>
      </div>

      <div id="emergency-rider-map" class="h-[480px] w-full"></div>

      <!-- Live badge -->
      <div v-if="isMapReady && location.lat"
        class="absolute top-4 left-4 bg-white/90 backdrop-blur-sm px-3 py-2 rounded-xl shadow-lg flex items-center gap-2 z-[500]">
        <span class="w-2 h-2 bg-red-500 rounded-full animate-pulse"></span>
        <span class="text-xs font-bold text-gray-700">RIDER LIVE GPS</span>
      </div>

      <!-- Crash alert badge on map -->
      <div v-if="isMapReady && crashDetected && crashEvents.length > 0"
        class="absolute top-4 right-4 bg-red-600 text-white px-3 py-1.5 rounded-xl shadow-xl flex items-center gap-1.5 z-[500] border-2 border-white animate-pulse">
        <span class="material-icons text-sm">warning</span>
        <span class="text-xs font-black uppercase tracking-wider">Crash Site Pinned</span>
      </div>

      <!-- Last updated -->
      <div v-if="isMapReady && lastUpdated"
        class="absolute bottom-4 right-4 bg-white/90 backdrop-blur-sm px-3 py-2 rounded-xl shadow-lg">
        <p class="text-xs text-gray-500">Updated: {{ lastUpdated }}</p>
      </div>
    </div>

  </div>
</template>

<script setup>
import { ref, watch, onMounted, onBeforeUnmount, nextTick } from 'vue';
import { reverseGeocodeLocation } from '../utils/reverseGeocode';
import L from 'leaflet';
import 'leaflet/dist/leaflet.css';

const props = defineProps({
  location:      { type: Object, default: () => ({ lat: null, lng: null }) },
  speed:         { type: Number, default: 0 },
  speedLimit:    { type: Number, default: 60 },
  satellites:    { type: Number, default: 0 },
  isOverSpeed:   { type: Boolean, default: false },
  crashEvents:   { type: Array, default: () => [] },
  crashDetected: { type: Boolean, default: false },
  riderPhoto:    { type: String, default: '' }
});

// ── State ──────────────────────────────────────────────────────────────────
const isMapReady     = ref(false);
const currentAddress = ref('Fetching address...');
const lastUpdated    = ref('');
const addressCache   = new Map();

let mapInstance  = null;
let riderMarker  = null;
let pathLine     = null;
let crashMarkers = [];
const pathCoords = [];

// ── Helpers ────────────────────────────────────────────────────────────────
function formatLatLng(lat, lng) {
  return lat && lng ? `${Number(lat).toFixed(6)}, ${Number(lng).toFixed(6)}` : 'No GPS Fix';
}

async function reverseGeocode(lat, lng) {
  if (!lat || !lng) return null;
  return reverseGeocodeLocation(lat, lng);
}

const riderFacingLeft = ref(false);
const isMovingFromCoords = ref(false);
let movingHoldTimer = null;
let markerGlideFrame = null;

function computeMeters(lat1, lon1, lat2, lon2) {
  const R = 6371000;
  const dLat = (lat2 - lat1) * Math.PI / 180;
  const dLon = (lon2 - lon1) * Math.PI / 180;
  const a = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
            Math.cos(lat1 * Math.PI / 180) * Math.cos(lat2 * Math.PI / 180) *
            Math.sin(dLon / 2) * Math.sin(dLon / 2);
  return R * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
}

function animateRiderGlide(targetLat, targetLng, durationMs = 750) {
  if (!riderMarker) return;
  const startLatLng = riderMarker.getLatLng();
  if (!startLatLng) {
    riderMarker.setLatLng([targetLat, targetLng]);
    return;
  }
  const distM = computeMeters(startLatLng.lat, startLatLng.lng, targetLat, targetLng);
  if (Math.abs(targetLng - startLatLng.lng) > 0.000015) {
    riderFacingLeft.value = targetLng < startLatLng.lng;
  }
  if (distM >= 1.8 && distM < 5000) {
    isMovingFromCoords.value = true;
    if (movingHoldTimer) clearTimeout(movingHoldTimer);
    movingHoldTimer = setTimeout(() => {
      isMovingFromCoords.value = false;
      if (riderMarker && isMapReady.value) riderMarker.setIcon(createRiderIcon());
    }, 3500);
  }
  if (distM < 0.5 || distM > 2000) {
    riderMarker.setLatLng([targetLat, targetLng]);
    return;
  }
  if (markerGlideFrame) cancelAnimationFrame(markerGlideFrame);
  const startTime = performance.now();
  const sLat = startLatLng.lat;
  const sLng = startLatLng.lng;
  const step = (now) => {
    const t = Math.min(1, (now - startTime) / durationMs);
    const ease = t * (2 - t);
    if (riderMarker) {
      riderMarker.setLatLng([sLat + (targetLat - sLat) * ease, sLng + (targetLng - sLng) * ease]);
    }
    if (t < 1) {
      markerGlideFrame = requestAnimationFrame(step);
    } else {
      markerGlideFrame = null;
    }
  };
  markerGlideFrame = requestAnimationFrame(step);
}

function createRiderIcon() {
  const spd = Number(props.speed || 0);
  const moving = spd >= 2.5 || isMovingFromCoords.value;
  const flipTransform = riderFacingLeft.value ? 'scaleX(-1)' : 'scaleX(1)';
  const wheelClass = moving ? 'ec-bike-wheel-spin' : '';
  const bodyClass = moving ? 'ec-bike-riding-bob' : '';

  const avatarBadgeHtml = props.riderPhoto
    ? `<div style="position:absolute; top:-8px; left:50%; transform:translateX(-50%); width:22px; height:22px; border-radius:50%; overflow:hidden; border:2px solid #ffffff; background:#061B2B; box-shadow:0 2px 6px rgba(0,0,0,0.45); z-index:5;">
         <img src="${props.riderPhoto}" style="width:100%; height:100%; object-fit:cover; display:block;" alt="Rider" />
       </div>`
    : '';

  const speedPillHtml = moving && spd > 0
    ? `<div style="position:absolute; bottom:-10px; left:50%; transform:translateX(-50%); background:#061B2B; color:#70E34A; border:1.5px solid #00B85C; border-radius:999px; padding:1px 6px; font-size:9px; font-weight:800; white-space:nowrap; z-index:6; box-shadow:0 2px 6px rgba(0,0,0,0.5);">
         ${spd.toFixed(0)} km/h
       </div>`
    : '';

  return L.divIcon({
    html: `
      <div style="position:relative; width:64px; height:64px; display:flex; align-items:center; justify-content:center;">
        <div style="position:absolute; width:54px; height:54px; border-radius:50%; background:${moving ? '#00B85C' : '#3D52A0'}; opacity:${moving ? '0.45' : '0.3'}; animation:ping ${moving ? '1.1s' : '2s'} cubic-bezier(0,0,0.2,1) infinite;"></div>
        <div class="${bodyClass}" style="position:relative; width:50px; height:50px; border-radius:50%; background:radial-gradient(circle at 30% 30%, #143558, #061B2B); border:2.5px solid ${moving ? '#70E34A' : '#ffffff'}; box-shadow:0 6px 16px rgba(0,0,0,0.5); display:flex; align-items:center; justify-content:center; z-index:3;">
          ${avatarBadgeHtml}
          <svg style="width:38px; height:32px; transform:${flipTransform}; overflow:visible;" viewBox="0 0 100 80" fill="none">
            ${moving ? '<ellipse cx="10" cy="56" rx="8" ry="3" fill="#70E34A" opacity="0.8" class="ec-bike-exhaust" />' : ''}
            <g transform="translate(24, 58)">
              <g class="${wheelClass}">
                <circle cx="0" cy="0" r="11" stroke="#0F172A" stroke-width="4" fill="#061B2B"/>
                <circle cx="0" cy="0" r="8" stroke="#70E34A" stroke-width="1.5" stroke-dasharray="4 3"/>
                <line x1="-8" y1="0" x2="8" y2="0" stroke="#38BDF8" stroke-width="1.5"/>
                <line x1="0" y1="-8" x2="0" y2="8" stroke="#38BDF8" stroke-width="1.5"/>
              </g>
            </g>
            <g transform="translate(76, 58)">
              <g class="${wheelClass}">
                <circle cx="0" cy="0" r="11" stroke="#0F172A" stroke-width="4" fill="#061B2B"/>
                <circle cx="0" cy="0" r="8" stroke="#70E34A" stroke-width="1.5" stroke-dasharray="4 3"/>
                <line x1="-8" y1="0" x2="8" y2="0" stroke="#38BDF8" stroke-width="1.5"/>
                <line x1="0" y1="-8" x2="0" y2="8" stroke="#38BDF8" stroke-width="1.5"/>
              </g>
            </g>
            <path d="M22 48 L38 44 L54 34 L73 33 L84 40 L74 50 L54 54 L36 54 Z" fill="#00B85C" stroke="#ECFDF5" stroke-width="1.5" stroke-linejoin="round"/>
            <line x1="76" y1="58" x2="67" y2="33" stroke="#E2E8F0" stroke-width="3" stroke-linecap="round"/>
            <path d="M36 44 C38 30, 46 22, 56 22 L62 32 L46 45 Z" fill="#38BDF8" stroke="#ffffff" stroke-width="1.2"/>
            <line x1="55" y1="26" x2="68" y2="34" stroke="#38BDF8" stroke-width="4" stroke-linecap="round"/>
            <circle cx="57" cy="16" r="7.5" fill="#70E34A" stroke="#ffffff" stroke-width="1.5"/>
            <path d="M58 13 L64 16 L62 19 L57 18 Z" fill="#061B2B"/>
          </svg>
          ${speedPillHtml}
        </div>
      </div>
    `,
    className: 'animated-ec-rider-marker',
    iconSize: [64, 64],
    iconAnchor: [32, 32],
    popupAnchor: [0, -30]
  });
}

function createCrashMarkerIcon() {
  return L.divIcon({
    html: `
      <div style="position:relative;display:flex;align-items:center;justify-content:center;width:48px;height:48px;">
        <div style="position:absolute;width:48px;height:48px;border-radius:50%;background:#ef4444;opacity:0.6;animation:ping 1.5s cubic-bezier(0, 0, 0.2, 1) infinite;"></div>
        <div style="width:38px;height:38px;border-radius:50%;background:#dc2626;border:3px solid white;box-shadow:0 4px 14px rgba(220,38,38,0.7);display:flex;align-items:center;justify-content:center;position:relative;z-index:2;">
          <span style="font-size:20px;color:white;font-weight:bold;">⚠️</span>
        </div>
      </div>
    `,
    className: 'emergency-crash-marker',
    iconSize: [48, 48],
    iconAnchor: [24, 24],
    popupAnchor: [0, -26]
  });
}

function buildPopup(lat, lng, address, speed) {
  return `
    <div style="min-width:220px;font-family:sans-serif;">
      <div style="display:flex;align-items:center;gap:8px;margin-bottom:10px;">
        <span style="font-size:24px;">🏍️</span>
        <strong style="color:#3D52A0;font-size:15px;">Rider Location</strong>
      </div>
      <div style="background:#EDE8F5;padding:8px;border-radius:8px;margin-bottom:8px;">
        <p style="margin:0;font-size:12px;color:#3D52A0;"><strong>📍 Address:</strong></p>
        <p style="margin:4px 0 0;font-size:12px;color:#444;">${address || 'Loading...'}</p>
      </div>
      <p style="margin:4px 0;font-size:12px;"><strong>🛰️ Coordinates:</strong> ${lat.toFixed(6)}, ${lng.toFixed(6)}</p>
      <p style="margin:4px 0;font-size:12px;"><strong>⚡ Speed:</strong> ${speed.toFixed(1)} km/h</p>
      <a href="https://www.google.com/maps?q=${lat},${lng}" target="_blank"
        style="display:inline-block;margin-top:8px;padding:6px 12px;background:#3D52A0;color:white;
               text-decoration:none;border-radius:8px;font-size:12px;font-weight:bold;">
        Open in Google Maps →
      </a>
    </div>`;
}

// ── Render Crash Markers ──────────────────────────────────────────────────
async function updateCrashMarkers() {
  if (!mapInstance || !isMapReady.value) return;

  // Clear existing crash markers
  crashMarkers.forEach(m => m.remove());
  crashMarkers = [];

  // Only display crash marker on the map if crash is actively detected!
  if (!props.crashDetected) return;

  const validCrashes = (props.crashEvents || []).filter(c => {
    const lat = Number(c.lat);
    const lng = Number(c.lng);
    return !isNaN(lat) && !isNaN(lng) && lat !== 0 && lng !== 0;
  });

  for (const crash of validCrashes) {
    const lat = Number(crash.lat);
    const lng = Number(crash.lng);

    const marker = L.marker([lat, lng], {
      icon: createCrashMarkerIcon()
    }).addTo(mapInstance);

    marker.bindPopup(`
      <div style="min-width:240px;font-family:sans-serif;">
        <div style="display:flex;align-items:center;gap:8px;margin-bottom:8px;color:#dc2626;">
          <span style="font-size:22px;">🚨</span>
          <strong style="font-size:14px;text-transform:uppercase;">Crash Site Alert!</strong>
        </div>
        <div style="background:#fee2e2;padding:8px;border-radius:8px;margin-bottom:8px;border:1px solid #fca5a5;">
          <p style="margin:0;font-size:11px;color:#991b1b;font-weight:bold;">📍 CRASH LOCATION</p>
          <p id="crash-popup-addr-${crash.timestamp || lat}" style="margin:3px 0 0;font-size:12px;color:#7f1d1d;">Loading address...</p>
        </div>
        <div style="display:grid;grid-template-columns:1fr 1fr;gap:4px;font-size:11px;color:#333;margin-bottom:8px;">
          <p style="margin:2px 0;"><strong>💥 Impact:</strong> ${crash.impactStrength || 'Severe'} g</p>
          <p style="margin:2px 0;"><strong>📐 Lean:</strong> ${crash.roll ? Math.abs(crash.roll).toFixed(1) + '°' : 'N/A'}</p>
          <p style="margin:2px 0;grid-column:span 2;"><strong>🕒 Time:</strong> ${new Date(crash.timestamp || Date.now()).toLocaleTimeString()}</p>
        </div>
        <a href="https://www.google.com/maps?q=${lat},${lng}" target="_blank"
          style="display:block;text-align:center;padding:7px 12px;background:#dc2626;color:white;
                 text-decoration:none;border-radius:8px;font-size:12px;font-weight:bold;">
          🚨 Navigate to Crash Site →
        </a>
      </div>
    `);

    // Fetch address for popup
    reverseGeocode(lat, lng).then(addr => {
      const el = document.getElementById(`crash-popup-addr-${crash.timestamp || lat}`);
      if (el) el.innerText = addr || `${lat.toFixed(5)}, ${lng.toFixed(5)}`;
    });

    crashMarkers.push(marker);
  }

  // If a crash was detected, pan directly to the latest crash and open its popup
  if (validCrashes.length > 0 && props.crashDetected) {
    const latestCrash = validCrashes[0];
    mapInstance.setView([Number(latestCrash.lat), Number(latestCrash.lng)], 16);
    if (crashMarkers.length > 0) {
      setTimeout(() => crashMarkers[0].openPopup(), 200);
    }
  }
}

// ── Map Init ───────────────────────────────────────────────────────────────
const initMap = async () => {
  await nextTick();
  const el = document.getElementById('emergency-rider-map');
  if (!el) return;

  // Default to crash location if present, else rider location, else PH
  const firstCrash = (props.crashEvents || []).find(c => c.lat && c.lng && c.lat !== 0);
  const initialLat = (props.crashDetected && firstCrash) ? firstCrash.lat : (props.location.lat || 14.5995);
  const initialLng = (props.crashDetected && firstCrash) ? firstCrash.lng : (props.location.lng || 120.9842);
  const initialZoom = (props.location.lat || firstCrash) ? 15 : 6;

  if (mapInstance) { mapInstance.remove(); mapInstance = null; }

  setTimeout(() => {
    mapInstance = L.map(el, { center: [initialLat, initialLng], zoom: initialZoom, zoomControl: true });

    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      attribution: '&copy; OpenStreetMap contributors',
      maxZoom: 19
    }).addTo(mapInstance);

    // Rider marker
    riderMarker = L.marker([initialLat, initialLng], { icon: createRiderIcon() }).addTo(mapInstance);
    riderMarker.bindPopup(buildPopup(initialLat, initialLng, 'Loading...', props.speed));

    // Path polyline (trail)
    pathLine = L.polyline([], {
      color: '#7091E6', weight: 3, opacity: 0.7, dashArray: '6,4'
    }).addTo(mapInstance);

    isMapReady.value = true;

    // Fetch initial address
    if (props.location.lat) {
      reverseGeocode(initialLat, initialLng).then(addr => {
        currentAddress.value = addr || formatLatLng(initialLat, initialLng);
        riderMarker.setPopupContent(buildPopup(initialLat, initialLng, addr, props.speed));
      });
      lastUpdated.value = new Date().toLocaleTimeString();
    } else {
      currentAddress.value = 'Waiting for GPS fix...';
    }

    // Render crash markers
    updateCrashMarkers();
  }, 100);
};

// ── Center on rider ────────────────────────────────────────────────────────
const centerOnRider = () => {
  if (mapInstance && props.location?.lat && props.location?.lng) {
    mapInstance.setView([Number(props.location.lat), Number(props.location.lng)], 16, { animate: true });
    riderMarker?.openPopup();
  }
};

// ── Center on latest crash ────────────────────────────────────────────────
const centerOnCrash = () => {
  const firstCrash = (props.crashEvents || []).find(c => c.lat && c.lng && c.lat !== 0);
  if (mapInstance && firstCrash) {
    mapInstance.setView([Number(firstCrash.lat), Number(firstCrash.lng)], 16, { animate: true });
    if (crashMarkers.length > 0) crashMarkers[0].openPopup();
  }
};

// ── Watch crash events ────────────────────────────────────────────────────
watch(
  () => [props.crashEvents, props.crashDetected],
  () => {
    updateCrashMarkers();
  },
  { deep: true }
);

// ── Watch rider photo, speed, or movement state updates ───────────────────
watch(
  () => [props.riderPhoto, Math.round(Number(props.speed || 0)), isMovingFromCoords.value, riderFacingLeft.value],
  () => {
    if (riderMarker && isMapReady.value) {
      riderMarker.setIcon(createRiderIcon());
    }
  }
);

// ── Watch location changes (real-time GPS updates) ─────────────────────────
let hasInitialZoom = false;

watch(
  () => props.location,
  async (newLoc) => {
    if (!mapInstance || !riderMarker || !newLoc?.lat || !newLoc?.lng || !isMapReady.value) return;

    const lat = Number(newLoc.lat);
    const lng = Number(newLoc.lng);
    if (!lat || !lng || isNaN(lat) || isNaN(lng)) return;

    // Smoothly glide marker & trigger riding animation
    animateRiderGlide(lat, lng, 750);
    riderMarker.setIcon(createRiderIcon());

    // First coordinate reception: zoom directly in to street level
    if (!hasInitialZoom) {
      hasInitialZoom = true;
      mapInstance.setView([lat, lng], 16, { animate: true });
    } else if (!props.crashDetected) {
      mapInstance.panTo([lat, lng], { animate: true, duration: 0.8 });
    }

    // Add to path trail (keep last 100 points)
    pathCoords.push([lat, lng]);
    if (pathCoords.length > 100) pathCoords.shift();
    pathLine.setLatLngs(pathCoords);

    // Update timestamp
    lastUpdated.value = new Date().toLocaleTimeString();

    // Reverse geocode (throttled via cache)
    const addr = await reverseGeocode(lat, lng);
    currentAddress.value = addr || formatLatLng(lat, lng);
    riderMarker.setPopupContent(buildPopup(lat, lng, addr, props.speed));
  },
  { deep: true, immediate: true }
);

// ── Lifecycle ──────────────────────────────────────────────────────────────
onMounted(() => initMap());

onBeforeUnmount(() => {
  if (mapInstance) { mapInstance.remove(); mapInstance = null; }
  riderMarker = null; pathLine = null;
});
</script>

<style scoped>
#emergency-rider-map { border-radius: 1rem; }

:deep(.leaflet-control-zoom) {
  border: none !important;
  box-shadow: 0 4px 12px rgba(0,0,0,.15) !important;
  border-radius: 12px !important;
  overflow: hidden;
}
:deep(.leaflet-control-zoom a) {
  width: 36px !important; height: 36px !important;
  line-height: 36px !important; font-size: 20px !important;
  color: #3D52A0 !important; background: white !important;
  border: none !important; transition: all .3s !important;
}
:deep(.leaflet-control-zoom a:hover) { background: #7091E6 !important; color: white !important; }
:deep(.leaflet-popup-content-wrapper) { border-radius: 12px !important; box-shadow: 0 4px 20px rgba(0,0,0,.15) !important; }

@keyframes ecWheelSpin {
  from { transform: rotate(0deg); }
  to { transform: rotate(360deg); }
}
:deep(.ec-bike-wheel-spin) {
  animation: ecWheelSpin 0.45s linear infinite;
}
@keyframes ecRiderBob {
  0%, 100% { transform: translateY(0px) rotate(0deg); }
  50% { transform: translateY(-3px) rotate(-2deg); }
}
:deep(.ec-bike-riding-bob) {
  animation: ecRiderBob 0.55s ease-in-out infinite;
}
@keyframes ecExhaustPulse {
  0%, 100% { opacity: 0.35; transform: scaleX(0.8); }
  50% { opacity: 0.95; transform: scaleX(1.35); }
}
:deep(.ec-bike-exhaust) {
  transform-origin: right center;
  animation: ecExhaustPulse 0.25s ease-in-out infinite;
}
</style>
