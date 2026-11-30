<template>
  <div class="space-y-4">
    <!-- GPS Source Selector -->
    <div class="bg-gradient-to-r from-blue-500/10 to-purple-500/10 rounded-2xl p-4 border border-blue-500/20">
      <div class="flex flex-col gap-4">
        <!-- Header -->
        <div class="flex items-center gap-3">
          <div class="bg-blue-500 p-2 rounded-xl">
            <span class="material-icons text-white text-2xl">settings_input_antenna</span>
          </div>
          <div>
            <h4 class="text-sm font-bold text-gray-800">GPS Source</h4>
            <p class="text-xs text-gray-500">Select location data source</p>
          </div>
        </div>
        
        <!-- Buttons - Responsive Grid (2 Sources: Module vs Phone) -->
        <div class="grid grid-cols-1 sm:grid-cols-2 gap-3">
          <button
            @click="setGPSSource('module')"
            :class="[
              'px-4 py-3 rounded-xl text-sm font-semibold transition-all duration-300 flex items-center justify-center gap-2',
              gpsSource === 'module' 
                ? 'bg-blue-600 text-white shadow-lg shadow-blue-500/20' 
                : 'bg-white text-gray-600 hover:bg-gray-100'
            ]"
          >
            <span class="material-icons text-lg">router</span>
            <span>🏍️ GPS Module</span>
          </button>
          <button
            @click="setGPSSource('phone')"
            :class="[
              'px-4 py-3 rounded-xl text-sm font-semibold transition-all duration-300 flex items-center justify-center gap-2',
              gpsSource === 'phone' 
                ? 'bg-emerald-600 text-white shadow-lg shadow-emerald-500/20' 
                : 'bg-white text-gray-600 hover:bg-gray-100'
            ]"
          >
            <span class="material-icons text-lg">smartphone</span>
            <span>📱 Phone GPS</span>
          </button>
        </div>

        <!-- Hardware GPS Fix Status Banner (when GPS Module is active) -->
        <div v-if="gpsSource === 'module'" class="text-xs rounded-xl p-3.5 border transition-all shadow-md"
          :class="hasModuleFix ? 'bg-emerald-500/15 border-emerald-500/40 text-emerald-300' : 'bg-amber-500/15 border-amber-500/40 text-amber-300'"
        >
          <div class="flex items-center gap-2 font-bold">
            <span class="material-icons text-base">{{ hasModuleFix ? 'satellite_alt' : 'sync' }}</span>
            <span>{{ hasModuleFix ? 'Hardware GPS: 3D Satellite Fix Active' : 'Auto-Fallback: Tracking via Phone GPS (Hardware GPS Searching)' }}</span>
          </div>
          <p class="mt-1 text-[11px] text-slate-200">
            {{ hasModuleFix 
                ? 'Receiving high-accuracy satellite coordinates directly from the motorcycle module.' 
                : 'Motorcycle GPS has no satellite lock (indoors or bench test). The system automatically uses Phone GPS so your real-time position and trips are never lost.' }}
          </p>
        </div>
      </div>
    </div>

    <!-- Location Info Card -->
    <div class="bg-gradient-to-r from-[#7091E6]/10 to-[#3D52A0]/10 rounded-2xl p-4 md:p-6 border border-[#7091E6]/20">
      <div class="flex flex-col md:flex-row items-start gap-4">
        <!-- Icon and Info -->
        <div class="flex items-start gap-3 flex-1 w-full">
          <div class="bg-gradient-to-br from-[#7091E6] to-[#3D52A0] p-3 rounded-xl flex-shrink-0">
            <span class="material-icons text-white text-3xl">my_location</span>
          </div>
          <div class="flex-1 min-w-0">
            <h3 class="text-lg font-bold text-[#3D52A0] mb-2">Current Location</h3>
            <!-- ✅ Show address instead of coordinates -->
            <div class="flex items-start gap-2 text-sm text-gray-700 mb-2">
              <span class="material-icons text-sm flex-shrink-0 mt-0.5">place</span>
              <span class="font-medium break-words">{{ currentAddress }}</span>
            </div>
            <div class="flex items-center gap-2 text-xs text-gray-500">
              <span class="material-icons text-xs">my_location</span>
              <span class="font-mono">{{ formatLatLng(location.lat, location.lng) }}</span>
            </div>
            <div class="flex items-center gap-2 mt-2">
              <span class="w-2 h-2 rounded-full animate-pulse flex-shrink-0"
                :class="activeLocationSource === 'module' ? 'bg-blue-500' : 'bg-emerald-500'"></span>
              <span class="text-xs text-gray-600 font-medium">
                Source: {{ activeLocationLabel }}
              </span>
            </div>
          </div>
        </div>
        
        <!-- Action / Status Badge -->
        <div class="flex flex-col sm:flex-row md:flex-col gap-2 w-full md:w-auto">
          <div class="inline-flex items-center justify-center gap-2 px-4 py-2.5 bg-emerald-500/15 border border-emerald-500/30 text-emerald-400 text-xs font-bold rounded-xl shadow-sm whitespace-nowrap">
            <span class="w-2 h-2 rounded-full bg-emerald-400 animate-pulse"></span>
            <span>Auto-Location Active</span>
          </div>
          <button 
            v-if="hasCrashLocation"
            @click="centerOnCrash"
            class="inline-flex items-center justify-center gap-1.5 px-4 py-2.5 bg-gradient-to-r from-red-600 to-rose-700 hover:from-red-700 hover:to-rose-800 text-white text-xs font-bold rounded-xl shadow-md hover:shadow-lg transition-all animate-pulse whitespace-nowrap"
          >
            <span class="material-icons text-base">warning</span>
            <span>View Crash Site</span>
          </button>
          <a 
            v-if="location.lat && location.lng"
            :href="`https://www.google.com/maps?q=${location.lat},${location.lng}`" 
            target="_blank"
            class="inline-flex items-center justify-center gap-2 px-4 py-2.5 bg-gradient-to-r from-[#7091E6] to-[#5571c6] text-white text-xs font-semibold rounded-xl hover:from-[#3D52A0] hover:to-[#2a3a70] transition-all duration-300 shadow-md hover:shadow-lg transform hover:scale-105 whitespace-nowrap"
          >
            <span class="material-icons text-base">open_in_new</span>
            <span>Open in Maps</span>
          </a>
        </div>
      </div>
    </div>

    <!-- Map Container -->
    <div class="relative rounded-2xl overflow-hidden shadow-2xl border-4 border-white/50">
      <!-- Loading State -->
      <div v-if="!isMapReady" class="absolute inset-0 flex items-center justify-center bg-gray-100 z-10">
        <div class="text-center">
          <div class="animate-spin rounded-full h-12 w-12 border-b-2 border-[#7091E6] mx-auto mb-3"></div>
          <p class="text-sm text-gray-600 font-medium">Loading map...</p>
        </div>
      </div>
      
      <div id="location-section-map" class="h-[450px] w-full"></div>
      
      <div v-if="isMapReady" class="absolute top-4 right-4 bg-[#061B2B]/90 backdrop-blur-md border border-white/15 px-3.5 py-2 rounded-xl shadow-xl z-[450]">
        <div class="flex items-center gap-2">
          <span class="w-2.5 h-2.5 rounded-full" :class="isRiderMoving ? 'bg-[#00B85C] animate-ping' : 'bg-blue-400 animate-pulse'"></span>
          <span class="text-xs font-bold text-white">
            {{ isRiderMoving ? `🏍️ Riding Live (${Number(props.speed || 0).toFixed(1)} kph)` : (props.engineRunning ? '🏍️ Engine Running (Ready)' : '📍 Rider Position') }}
          </span>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup>
import { ref, computed, watch, onMounted, onBeforeUnmount, nextTick } from 'vue';
import L from 'leaflet';
import 'leaflet/dist/leaflet.css';
import { useAuthStore } from '../stores/auth';
import { reverseGeocodeLocation } from '../utils/reverseGeocode';

const authStore = useAuthStore();

const props = defineProps({
  location: {
    type: Object,
    required: true,
    default: () => ({ lat: null, lng: null })
  },
  user: {
    type: Object,
    default: () => ({})
  },
  crashEvents: {
    type: Array,
    default: () => []
  },
  crashDetected: {
    type: Boolean,
    default: false
  },
  speed: {
    type: Number,
    default: 0
  },
  engineRunning: {
    type: Boolean,
    default: false
  }
});

const emit = defineEmits(['update-location']);

// ✅ NEW: Address cache to avoid repeated API calls
const addressCache = ref(new Map());
const currentAddress = ref('Loading address...');

function formatLatLng(lat, lng) {
  return lat && lng ? `${Number(lat).toFixed(6)}, ${Number(lng).toFixed(6)}` : 'N/A';
}

// ✅ CORS-safe deduplicated Reverse Geocoding Function
async function reverseGeocode(lat, lng) {
  if (!lat || !lng) return null;
  return reverseGeocodeLocation(lat, lng);
}

let mapInstance = null;
let marker = null;
let riderPathLine = null;
const riderPathCoords = [];
let crashMarkers = [];
let markerGlideFrame = null;
const riderFacingLeft = ref(false);
const isMovingFromCoords = ref(false);
let movingHoldTimer = null;

const isRiderMoving = computed(() => {
  return Number(props.speed || 0) >= 2.5 || isMovingFromCoords.value;
});

function animateMarkerGlide(targetLat, targetLng, durationMs = 750) {
  if (!marker) return;
  const startLatLng = marker.getLatLng();
  if (!startLatLng) {
    marker.setLatLng([targetLat, targetLng]);
    return;
  }
  const distM = computeMetersBetween(startLatLng.lat, startLatLng.lng, targetLat, targetLng);
  // Update facing direction if rider moved east/west
  if (Math.abs(targetLng - startLatLng.lng) > 0.000015) {
    riderFacingLeft.value = targetLng < startLatLng.lng;
  }
  if (distM >= 1.8 && distM < 5000) {
    isMovingFromCoords.value = true;
    if (movingHoldTimer) clearTimeout(movingHoldTimer);
    movingHoldTimer = setTimeout(() => {
      isMovingFromCoords.value = false;
      if (marker && isMapReady.value) marker.setIcon(createLocationMarkerIcon());
    }, 3500);
  }
  if (distM < 0.5 || distM > 2000) {
    marker.setLatLng([targetLat, targetLng]);
    return;
  }
  if (markerGlideFrame) cancelAnimationFrame(markerGlideFrame);
  const startTime = performance.now();
  const sLat = startLatLng.lat;
  const sLng = startLatLng.lng;
  const step = (now) => {
    const t = Math.min(1, (now - startTime) / durationMs);
    const ease = t * (2 - t); // easeOutQuad
    const curLat = sLat + (targetLat - sLat) * ease;
    const curLng = sLng + (targetLng - sLng) * ease;
    if (marker) marker.setLatLng([curLat, curLng]);
    if (t < 1) {
      markerGlideFrame = requestAnimationFrame(step);
    } else {
      markerGlideFrame = null;
    }
  };
  markerGlideFrame = requestAnimationFrame(step);
}
const isMapReady = ref(false);
const isGettingLocation = ref(false);
const gpsSource = ref('module'); // 'module' or 'phone'
let phoneLocation = ref({ lat: null, lng: null });
let moduleLocation = ref({ lat: null, lng: null });
let phoneWatchId = null;

// Check if hardware GPS module currently has valid non-zero coordinates
const hasModuleFix = computed(() => {
  const lat = Number(props.location?.lat);
  const lng = Number(props.location?.lng);
  return !isNaN(lat) && !isNaN(lng) && lat !== 0 && lng !== 0;
});

// Currently active tracking source
const activeLocationSource = computed(() => {
  if (gpsSource.value === 'phone') return 'phone';
  return hasModuleFix.value ? 'module' : 'phone_auto_fallback';
});

const activeLocationLabel = computed(() => {
  if (gpsSource.value === 'phone') return '📱 Phone GPS (Manual)';
  if (hasModuleFix.value) return '🏍️ GPS Module (3D Lock)';
  return '🔄 Phone GPS (Auto-Fallback Active)';
});

// Distance helper in meters for accurate delta-speed computation
function computeMetersBetween(lat1, lon1, lat2, lon2) {
  const R = 6371000; // meters
  const dLat = (lat2 - lat1) * Math.PI / 180;
  const dLon = (lon2 - lon1) * Math.PI / 180;
  const a = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
            Math.cos(lat1 * Math.PI / 180) * Math.cos(lat2 * Math.PI / 180) *
            Math.sin(dLon / 2) * Math.sin(dLon / 2);
  const c = 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
  return R * c;
}

// Track previous phone position and timestamp for high-accuracy speed
let lastPhoneWatchPos = null;
let lastPhoneWatchTime = null;
let lastPhoneWatchAcc = 999;

function computeAccuratePhoneSpeed(coords, timestamp) {
  const accuracy = typeof coords.accuracy === 'number' ? coords.accuracy : 999;

  // Reject coarse Wi-Fi / cell-tower triangulation fixes (> 30m error radius) for speed
  if (accuracy > 30) {
    return 0.0;
  }

  // Method A: Prefer native GPS Doppler speed (m/s -> km/h) when reported by mobile chipset
  if (coords.speed !== null && coords.speed !== undefined && !isNaN(coords.speed)) {
    const kmh = coords.speed * 3.6;
    // Apply 3.5 km/h stationary deadband to suppress indoor/standing GPS speed jitter
    return kmh >= 3.5 ? Math.round(kmh * 10) / 10 : 0.0;
  }

  // Method B: Fallback Haversine delta ONLY when accuracy is very tight (<= 15m)
  // and displacement clearly exceeds combined horizontal uncertainty Circle of Confusion
  const now = timestamp || Date.now();
  if (accuracy <= 15 && lastPhoneWatchPos && lastPhoneWatchTime && lastPhoneWatchAcc <= 15) {
    const dtSeconds = (now - lastPhoneWatchTime) / 1000;
    if (dtSeconds >= 1.5 && dtSeconds <= 12) {
      const distM = computeMetersBetween(
        lastPhoneWatchPos.lat, lastPhoneWatchPos.lng,
        coords.latitude, coords.longitude
      );
      const minMovementThreshold = Math.max(8.0, (accuracy + lastPhoneWatchAcc) * 0.75);
      if (distM >= minMovementThreshold) {
        const calculatedKmh = (distM / dtSeconds) * 3.6;
        if (calculatedKmh >= 4.0 && calculatedKmh <= 150) {
          return Math.round(calculatedKmh * 10) / 10;
        }
      }
    }
  }
  return 0.0;
}

// Start continuous phone location watch (powers automatic fallback)
const startPhoneLocationWatch = () => {
  if (!navigator.geolocation || phoneWatchId !== null) return;
  
  phoneWatchId = navigator.geolocation.watchPosition(
    (position) => {
      const lat = position.coords.latitude;
      const lng = position.coords.longitude;
      const speedKmh = computeAccuratePhoneSpeed(position.coords, position.timestamp);
      
      lastPhoneWatchPos = { lat, lng };
      lastPhoneWatchTime = position.timestamp || Date.now();
      lastPhoneWatchAcc = typeof position.coords.accuracy === 'number' ? position.coords.accuracy : 999;
      phoneLocation.value = { lat, lng };
      
      // Auto-fallback: if motorcycle GPS module has no fix, use phone location and speed!
      if (!hasModuleFix.value || gpsSource.value === 'phone') {
        emit('update-location', { 
          lat, 
          lng, 
          speed: speedKmh,
          source: (gpsSource.value === 'phone' ? 'phone' : 'phone_auto_fallback') 
        });
        updateLocationBySource();
      }
    },
    (err) => {
      console.warn('[LocationSection] Geolocation watch error:', err);
    },
    { enableHighAccuracy: true, maximumAge: 1000, timeout: 8000 }
  );
};

// Set GPS source
const setGPSSource = (source) => {
  gpsSource.value = source;
  console.log('[LocationSection] GPS source changed to:', source);
  
  if (source === 'phone' && (!phoneLocation.value.lat || !phoneLocation.value.lng)) {
    getUserLocation();
  } else {
    updateLocationBySource();
  }
};

// ✅ ENHANCED: Update location with address and dynamic icon
const updateLocationBySource = async () => {
  let newLocation = { lat: null, lng: null };
  
  if (gpsSource.value === 'module') {
    if (hasModuleFix.value) {
      newLocation = { lat: Number(props.location.lat), lng: Number(props.location.lng) };
    } else if (phoneLocation.value.lat && phoneLocation.value.lng) {
      // Auto-switch: if hardware has no fix, seamlessly track via phone GPS
      newLocation = { ...phoneLocation.value };
    }
  } else if (gpsSource.value === 'phone') {
    newLocation = { ...phoneLocation.value };
  }
  
  // Update map if location changed
  if (mapInstance && marker && newLocation.lat && newLocation.lng) {
    const prevLatLng = marker.getLatLng();
    const movedMeters = prevLatLng ? computeMetersBetween(prevLatLng.lat, prevLatLng.lng, newLocation.lat, newLocation.lng) : 999;
    if (movedMeters > 8 || !currentAddress.value || currentAddress.value === 'Loading address...') {
      mapInstance.panTo([newLocation.lat, newLocation.lng], { animate: true, duration: 0.75 });
    }
    animateMarkerGlide(newLocation.lat, newLocation.lng, 750);
    if (movedMeters >= 1.5 || riderPathCoords.length === 0) {
      riderPathCoords.push([newLocation.lat, newLocation.lng]);
      if (riderPathCoords.length > 120) riderPathCoords.shift();
      if (riderPathLine) riderPathLine.setLatLngs(riderPathCoords);
    }
    
    // ✅ Update marker icon with live riding animation state
    marker.setIcon(createLocationMarkerIcon());
    
    // ✅ Get address and update popup
    currentAddress.value = 'Loading address...';
    const address = await reverseGeocode(newLocation.lat, newLocation.lng);
    if (address) {
      currentAddress.value = address;
    }
    
    const sourceLabel = activeLocationLabel.value;
    
    marker.bindPopup(`
      <div style="min-width: 200px;">
        <h3 style="font-weight: bold; color: #3D52A0; margin-bottom: 8px;">📍 Current Location</h3>
        <p style="margin: 4px 0; font-size: 13px;"><strong>Address:</strong><br>${address || 'Loading...'}</p>
        <p style="margin: 4px 0; font-size: 11px; color: #666;"><strong>Coordinates:</strong> ${newLocation.lat.toFixed(6)}, ${newLocation.lng.toFixed(6)}</p>
        <p style="margin: 4px 0; font-size: 12px;"><strong>Source:</strong> ${sourceLabel}</p>
      </div>
    `);
  }
};

// Function to get user's current location (silent mode avoids disruptive alerts)
const getUserLocation = (silent = true) => {
  if (!navigator.geolocation) {
    if (!silent) alert('Geolocation is not supported by your browser');
    return;
  }

  isGettingLocation.value = true;

  navigator.geolocation.getCurrentPosition(
    (position) => {
      const lat = position.coords.latitude;
      const lng = position.coords.longitude;
      const speedKmh = computeAccuratePhoneSpeed(position.coords, position.timestamp);
      
      lastPhoneWatchPos = { lat, lng };
      lastPhoneWatchTime = position.timestamp || Date.now();
      lastPhoneWatchAcc = typeof position.coords.accuracy === 'number' ? position.coords.accuracy : 999;
      phoneLocation.value = { lat, lng };
      
      // Emit the new location and speed to parent component
      emit('update-location', { 
        lat, 
        lng, 
        speed: speedKmh,
        source: (gpsSource.value === 'phone' ? 'phone' : 'phone_auto_fallback') 
      });
      
      // Update location based on current source
      updateLocationBySource();
      
      // Update map immediately
      if (mapInstance && marker) {
        const displayLat = (gpsSource.value === 'module' && hasModuleFix.value) ? props.location.lat : lat;
        const displayLng = (gpsSource.value === 'module' && hasModuleFix.value) ? props.location.lng : lng;
        mapInstance.setView([displayLat, displayLng], 15);
        marker.setLatLng([displayLat, displayLng]);
      }
      
      isGettingLocation.value = false;
    },
    (error) => {
      console.warn('[LocationSection] Geolocation notice:', error.message);
      if (!silent) {
        let errorMessage = 'Unable to get your location. ';
        switch(error.code) {
          case error.PERMISSION_DENIED:
            errorMessage += 'Please allow location access in your browser settings.';
            break;
          case error.POSITION_UNAVAILABLE:
            errorMessage += 'Location information is unavailable.';
            break;
          case error.TIMEOUT:
            errorMessage += 'Location request timed out.';
            break;
          default:
            errorMessage += 'An unknown error occurred.';
        }
        alert(errorMessage);
      }
      isGettingLocation.value = false;
    },
    {
      enableHighAccuracy: true,
      timeout: 10000,
      maximumAge: 5000
    }
  );
};

// ✅ Dynamic Animated Motorcycle Rider Map Marker (reacts to live speed, movement & engine state)
function createLocationMarkerIcon() {
  const userPhoto = authStore.photoURL || authStore.user?.photoURL || props.user?.photoURL;
  const isModule = (gpsSource.value === 'module');
  const moving = isRiderMoving.value;
  const running = Boolean(props.engineRunning) || moving;
  const spd = Number(props.speed || 0);
  const themeColor = moving ? '#00B85C' : (isModule ? '#2563eb' : '#00B85C');
  const flipTransform = riderFacingLeft.value ? 'scaleX(-1)' : 'scaleX(1)';
  const wheelClass = moving ? 'map-bike-wheel-spin' : '';
  const bodyClass = moving ? 'map-bike-riding-bob' : (running ? 'map-bike-idle-pulse' : '');

  const avatarBadgeHtml = userPhoto
    ? `<div style="position:absolute; top:-8px; left:50%; transform:translateX(-50%); width:22px; height:22px; border-radius:50%; overflow:hidden; border:2px solid #ffffff; background:#061B2B; box-shadow:0 2px 6px rgba(0,0,0,0.45); z-index:5;">
         <img src="${userPhoto}" style="width:100%; height:100%; object-fit:cover; display:block;" alt="Rider" />
       </div>`
    : '';

  const speedPillHtml = moving && spd > 0
    ? `<div style="position:absolute; bottom:-10px; left:50%; transform:translateX(-50%); background:#061B2B; color:#70E34A; border:1.5px solid #00B85C; border-radius:999px; padding:1px 6px; font-size:9px; font-weight:800; white-space:nowrap; z-index:6; box-shadow:0 2px 6px rgba(0,0,0,0.5);">
         ${spd.toFixed(0)} kph
       </div>`
    : '';

  const windHtml = moving
    ? `<div class="map-bike-wind-1"></div><div class="map-bike-wind-2"></div>`
    : '';

  return L.divIcon({
    html: `
      <div style="position:relative; width:64px; height:64px; display:flex; align-items:center; justify-content:center;">
        <!-- Ground Radar Aura -->
        <div style="position:absolute; width:54px; height:54px; border-radius:50%; background:${themeColor}; opacity:${moving ? '0.42' : '0.24'}; animation:ping ${moving ? '1.1s' : '2.2s'} cubic-bezier(0,0,0.2,1) infinite;"></div>
        <!-- Circular Rider Stage -->
        <div class="${bodyClass}" style="position:relative; width:50px; height:50px; border-radius:50%; background:radial-gradient(circle at 30% 30%, #0F2E4E, #061B2B); border:2.5px solid ${moving ? '#70E34A' : '#ffffff'}; box-shadow:0 6px 16px rgba(0,0,0,0.5), 0 0 ${moving ? '14px rgba(0,184,92,0.7)' : '0px transparent'}; display:flex; align-items:center; justify-content:center; z-index:3;">
          ${avatarBadgeHtml}
          ${windHtml}
          <!-- Animated SVG Motorcycle & Helmet Rider -->
          <svg style="width:38px; height:32px; transform:${flipTransform}; overflow:visible;" viewBox="0 0 100 80" fill="none">
            <!-- Exhaust Plume when moving -->
            ${moving ? '<ellipse cx="10" cy="56" rx="8" ry="3" fill="#70E34A" opacity="0.8" class="map-bike-exhaust" />' : ''}
            <!-- Rear Wheel -->
            <g transform="translate(24, 58)">
              <g class="${wheelClass}">
                <circle cx="0" cy="0" r="11" stroke="#0F172A" stroke-width="4" fill="#061B2B"/>
                <circle cx="0" cy="0" r="8" stroke="#70E34A" stroke-width="1.5" stroke-dasharray="4 3"/>
                <line x1="-8" y1="0" x2="8" y2="0" stroke="#38BDF8" stroke-width="1.5"/>
                <line x1="0" y1="-8" x2="0" y2="8" stroke="#38BDF8" stroke-width="1.5"/>
              </g>
            </g>
            <!-- Front Wheel -->
            <g transform="translate(76, 58)">
              <g class="${wheelClass}">
                <circle cx="0" cy="0" r="11" stroke="#0F172A" stroke-width="4" fill="#061B2B"/>
                <circle cx="0" cy="0" r="8" stroke="#70E34A" stroke-width="1.5" stroke-dasharray="4 3"/>
                <line x1="-8" y1="0" x2="8" y2="0" stroke="#38BDF8" stroke-width="1.5"/>
                <line x1="0" y1="-8" x2="0" y2="8" stroke="#38BDF8" stroke-width="1.5"/>
              </g>
            </g>
            <!-- Bike Chassis & Fairing -->
            <path d="M22 48 L38 44 L54 34 L73 33 L84 40 L74 50 L54 54 L36 54 Z" fill="#00B85C" stroke="#ECFDF5" stroke-width="1.5" stroke-linejoin="round"/>
            <line x1="76" y1="58" x2="67" y2="33" stroke="#E2E8F0" stroke-width="3" stroke-linecap="round"/>
            <!-- Rider Torso & Arm -->
            <path d="M36 44 C38 30, 46 22, 56 22 L62 32 L46 45 Z" fill="#38BDF8" stroke="#ffffff" stroke-width="1.2"/>
            <line x1="55" y1="26" x2="68" y2="34" stroke="#38BDF8" stroke-width="4" stroke-linecap="round"/>
            <!-- Smart Helmet -->
            <circle cx="57" cy="16" r="7.5" fill="#70E34A" stroke="#ffffff" stroke-width="1.5"/>
            <path d="M58 13 L64 16 L62 19 L57 18 Z" fill="#061B2B"/>
          </svg>
          ${speedPillHtml}
        </div>
      </div>
    `,
    className: 'animated-motorcycle-rider-marker',
    iconSize: [64, 64],
    iconAnchor: [32, 32],
    popupAnchor: [0, -30]
  });
}

// Watch for profile photo, speed, or engine state updates to refresh animated rider marker dynamically
watch(
  () => [authStore.photoURL || authStore.user?.photoURL || props.user?.photoURL, isRiderMoving.value, props.engineRunning, Math.round(Number(props.speed || 0)), riderFacingLeft.value],
  () => {
    if (marker && isMapReady.value) {
      marker.setIcon(createLocationMarkerIcon());
    }
  }
);

// Function to create crash marker icon
function createCrashMarkerIcon() {
  return L.divIcon({
    html: '<div style="background-color: #dc2626; width: 32px; height: 32px; border-radius: 50%; display: flex; align-items: center; justify-content: center; border: 3px solid white; box-shadow: 0 2px 8px rgba(0,0,0,0.3);"><span style="color: white; font-size: 20px; font-weight: bold;">⚠</span></div>',
    className: 'crash-marker',
    iconSize: [32, 32],
    iconAnchor: [16, 32],
    popupAnchor: [0, -32]
  });
}

// ✅ ENHANCED: Add crash markers with addresses & automatic Device GPS fallback
async function addCrashMarkers() {
  if (!mapInstance || !isMapReady.value) return;
  
  // Clear existing crash markers
  crashMarkers.forEach(m => m.remove());
  crashMarkers = [];
  
  // Only display crash marker on the map if crash is actively detected!
  if (!props.crashDetected) return;
  
  console.log('[LocationSection] Adding crash markers:', props.crashEvents.length);
  
  // Add new crash markers with geocoding
  for (const crash of props.crashEvents) {
    const lat = Number(crash.lat) || (props.location?.lat ? Number(props.location.lat) : null);
    const lng = Number(crash.lng) || (props.location?.lng ? Number(props.location.lng) : null);
    const isValid = lat && lng && !isNaN(lat) && !isNaN(lng) && lat !== 0 && lng !== 0;

    if (isValid) {
      const isDeviceFallback = !crash.lat || crash.gpsSource === 'device_fallback' || !crash.hasGPS;
      const crashMarker = L.marker([lat, lng], {
        icon: createCrashMarkerIcon()
      }).addTo(mapInstance);
      
      // Initial popup with loading address
      let popupContent = `
        <div style="min-width: 250px;">
          <h3 style="font-weight: bold; color: #dc2626; margin-bottom: 8px; display: flex; align-items: center; gap: 8px;">
            <span style="font-size: 24px;">⚠️</span>
            <span>Crash Detected</span>
          </h3>
          <div style="background: #fee2e2; padding: 8px; border-radius: 8px; margin-bottom: 8px;">
            <p style="margin: 0; font-size: 13px; color: #991b1b;">
              <strong>📍 Location:</strong> <span id="crash-address-${crash.timestamp}">Loading address...</span>
            </p>
            <p style="margin: 4px 0 0; font-size: 11px; color: #b91c1c;">
              <strong>📡 Source:</strong> ${isDeviceFallback ? '📱 Device GPS Fallback (Module searching)' : '🏍️ GPS Module'}
            </p>
          </div>
          <p style="margin: 4px 0; font-size: 13px;"><strong>💥 Impact:</strong> ${crash.impactStrength || 'N/A'} g</p>
          <p style="margin: 4px 0; font-size: 13px;"><strong>🕐 Time:</strong> ${new Date(crash.timestamp).toLocaleString()}</p>
          <p style="margin: 4px 0; font-size: 11px; color: #666;"><strong>Coordinates:</strong> ${lat.toFixed(6)}, ${lng.toFixed(6)}</p>
          <a href="https://www.google.com/maps?q=${lat},${lng}" target="_blank" 
             style="display: inline-block; margin-top: 8px; padding: 6px 12px; background: #3b82f6; color: white; text-decoration: none; border-radius: 6px; font-size: 12px; font-weight: bold;">
            Open in Google Maps →
          </a>
        </div>
      `;
      
      crashMarker.bindPopup(popupContent);
      crashMarkers.push(crashMarker);
      
      // Geocode address asynchronously (with delay to respect rate limits)
      setTimeout(async () => {
        const address = await reverseGeocode(lat, lng);
        if (address) {
          // Update popup content with address
          const updatedPopup = popupContent.replace(
            `<span id="crash-address-${crash.timestamp}">Loading address...</span>`,
            `<span id="crash-address-${crash.timestamp}">${address}</span>`
          );
          crashMarker.setPopupContent(updatedPopup);
        }
      }, crashMarkers.length * 1100); // Stagger requests by 1.1 seconds
    }
  }
  
  console.log('[LocationSection] Added crash markers:', crashMarkers.length);
}

// Center map view on latest crash marker
const centerOnCrash = () => {
  if (!mapInstance || !props.crashEvents || props.crashEvents.length === 0) return;
  const crash = props.crashEvents[0];
  const lat = Number(crash.lat) || (props.location?.lat ? Number(props.location.lat) : null);
  const lng = Number(crash.lng) || (props.location?.lng ? Number(props.location.lng) : null);
  if (lat && lng && mapInstance) {
    mapInstance.setView([lat, lng], 17, { animate: true });
    if (crashMarkers.length > 0) {
      crashMarkers[0].openPopup();
    }
  }
};

const hasCrashLocation = computed(() => {
  // Only display View Crash Site if a crash is actively detected!
  if (!props.crashDetected) return false;
  if (!props.crashEvents || props.crashEvents.length === 0) return false;
  const c = props.crashEvents[0];
  const lat = Number(c.lat) || (props.location?.lat ? Number(props.location.lat) : null);
  const lng = Number(c.lng) || (props.location?.lng ? Number(props.location.lng) : null);
  return Boolean(lat && lng);
});

// Initialize map asynchronously
const initMap = async () => {
  await nextTick();
  
  const mapElement = document.getElementById('location-section-map');
  if (!mapElement) {
    console.warn("Map container not found");
    return;
  }

  // Check if location is valid
  const lat = props.location.lat || 14.5995;
  const lng = props.location.lng || 120.9842;

  try {
    // Remove existing map if any
    if (mapInstance) {
      mapInstance.remove();
      mapInstance = null;
    }

    // Create map with timeout to prevent blocking
    setTimeout(() => {
      mapInstance = L.map(mapElement, {
        center: [lat, lng],
        zoom: 13,
        zoomControl: true,
        attributionControl: true
      });

      // Add tile layer
      L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
        attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a>',
        maxZoom: 19
      }).addTo(mapInstance);

      // ✅ Live glowing route trail behind the moving motorcycle
      riderPathLine = L.polyline([[lat, lng]], {
        color: '#00B85C',
        weight: 4,
        opacity: 0.8,
        dashArray: '8, 6'
      }).addTo(mapInstance);

      // ✅ Add marker with dynamic animated motorcycle rider icon
      marker = L.marker([lat, lng], { 
        icon: createLocationMarkerIcon() 
      }).addTo(mapInstance);
      
      marker.bindPopup(`<b>📍 Current Location</b><br>Loading address...`);

      isMapReady.value = true;
      
      // ✅ Fetch address for current location
      reverseGeocode(lat, lng).then(address => {
        if (address) {
          currentAddress.value = address;
          const sourceLabel = gpsSource.value === 'module' 
            ? (hasModuleFix.value ? '🏍️ GPS Module' : '🏍️ GPS Module (Waiting for Fix)')
            : '📱 Phone GPS';
          marker.setPopupContent(`
            <div style="min-width: 200px;">
              <h3 style="font-weight: bold; color: #3D52A0; margin-bottom: 8px;">📍 Current Location</h3>
              <p style="margin: 4px 0; font-size: 13px;"><strong>Address:</strong><br>${address}</p>
              <p style="margin: 4px 0; font-size: 11px; color: #666;"><strong>Coordinates:</strong> ${lat.toFixed(6)}, ${lng.toFixed(6)}</p>
              <p style="margin: 4px 0; font-size: 12px;"><strong>Source:</strong> ${sourceLabel}</p>
            </div>
          `);
        }
      });
      
      // Add crash markers after map is ready
      setTimeout(() => {
        addCrashMarkers();
      }, 200);
    }, 100);
  } catch (error) {
    console.error("Error initializing map:", error);
  }
};

onMounted(() => {
  initMap();
  // Automatically start phone GPS tracking and auto-acquire location without clicking button
  startPhoneLocationWatch();
  getUserLocation(true);
});

// Watch for location changes from module
watch(
  () => props.location,
  (newLoc) => {
    if (mapInstance && marker && newLoc.lat && newLoc.lng && isMapReady.value) {
      try {
        // Store module location
        moduleLocation.value = { ...newLoc };
        
        // Update based on current source
        if (gpsSource.value === 'module') {
          updateLocationBySource();
        }
      } catch (error) {
        console.error("Error updating map:", error);
      }
    }
  },
  { deep: true }
);

// Watch for crash events and crash detection state changes
watch(
  () => [props.crashEvents, props.crashDetected],
  () => {
    console.log('[LocationSection] Crash state updated:', props.crashEvents.length, 'active:', props.crashDetected);
    addCrashMarkers();
  },
  { deep: true }
);

onBeforeUnmount(() => {
  // Clear continuous phone geolocation watch
  if (phoneWatchId !== null && navigator.geolocation) {
    navigator.geolocation.clearWatch(phoneWatchId);
    phoneWatchId = null;
  }

  // Clear crash markers
  crashMarkers.forEach(m => {
    try {
      m.remove();
    } catch (error) {
      console.error("Error removing crash marker:", error);
    }
  });
  crashMarkers = [];
  
  if (mapInstance) {
    try {
      mapInstance.remove();
    } catch (error) {
      console.error("Error removing map:", error);
    }
    mapInstance = null;
    marker = null;
  }
});
</script>

<style scoped>
/* Map styling */
#location-section-map {
  border-radius: 1rem;
}

/* Custom marker styling */
.marker-red {
  width: 25px;
  height: 41px;
  background-color: red;
  border-radius: 50%;
  display: flex;
  justify-content: center;
  align-items: center;
}

.marker-red .leaflet-marker-icon {
  filter: invert(1) hue-rotate(180deg);
}

/* Leaflet controls styling */
:deep(.leaflet-control-zoom) {
  border: none !important;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.15) !important;
  border-radius: 12px !important;
  overflow: hidden;
}

:deep(.leaflet-control-zoom a) {
  width: 36px !important;
  height: 36px !important;
  line-height: 36px !important;
  font-size: 20px !important;
  font-weight: bold !important;
  color: #3D52A0 !important;
  background: white !important;
  border: none !important;
  transition: all 0.3s ease !important;
}

:deep(.leaflet-control-zoom a:hover) {
  background: #7091E6 !important;
  color: white !important;
}

:deep(.leaflet-popup-content-wrapper) {
  border-radius: 12px !important;
  box-shadow: 0 4px 20px rgba(0, 0, 0, 0.15) !important;
}

:deep(.leaflet-popup-tip) {
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.1) !important;
}

/* ── Live Map Motorcycle Rider Animations ────────────────────────────── */
@keyframes mapWheelSpin {
  from { transform: rotate(0deg); }
  to { transform: rotate(360deg); }
}

:deep(.map-bike-wheel-spin) {
  animation: mapWheelSpin 0.45s linear infinite;
}

@keyframes mapRiderBob {
  0%, 100% { transform: translateY(0px) rotate(0deg); }
  50% { transform: translateY(-3px) rotate(-2deg); }
}

:deep(.map-bike-riding-bob) {
  animation: mapRiderBob 0.55s ease-in-out infinite;
}

@keyframes mapIdlePulse {
  0%, 100% { transform: scale(1); }
  50% { transform: scale(1.04); }
}

:deep(.map-bike-idle-pulse) {
  animation: mapIdlePulse 1.4s ease-in-out infinite;
}

@keyframes mapExhaustPulse {
  0%, 100% { opacity: 0.35; transform: scaleX(0.8); }
  50% { opacity: 0.95; transform: scaleX(1.35); }
}

:deep(.map-bike-exhaust) {
  transform-origin: right center;
  animation: mapExhaustPulse 0.25s ease-in-out infinite;
}
</style>