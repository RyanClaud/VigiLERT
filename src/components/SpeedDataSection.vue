<template>
  <section class="space-y-6">
    <!-- GPS Status Banner -->
    <div class="p-4 bg-gradient-to-r from-blue-500 to-blue-600 border-l-4 border-blue-700 text-white rounded-2xl shadow-xl">
      <div class="flex flex-wrap items-center justify-between gap-3">
        <div class="flex items-center gap-3">
          <span class="material-icons text-3xl animate-pulse">gps_fixed</span>
          <div>
            <p class="font-bold text-lg">High-Accuracy GPS Speed Tracking</p>
            <p class="text-xs sm:text-sm mt-0.5 opacity-90">
              Source: {{ gpsDiagnostics.method }}
              <span v-if="gpsDiagnostics.accuracyM !== null"> • Accuracy: ±{{ gpsDiagnostics.accuracyM }}m</span>
              <span v-if="gpsDiagnostics.satellites > 0"> • {{ gpsDiagnostics.satellites }} Sats</span>
            </p>
          </div>
        </div>
        <div class="flex items-center gap-2 bg-white/15 px-3 py-1.5 rounded-full">
          <div class="w-2.5 h-2.5 rounded-full animate-pulse" :class="signalDotClass"></div>
          <span class="text-xs font-bold uppercase tracking-wide">{{ signalQualityLabel }}</span>
        </div>
      </div>
    </div>

    <!-- Over-Speed Alert -->
    <div v-if="isOverSpeed" class="p-4 bg-gradient-to-r from-red-500 to-red-600 border-l-4 border-red-700 text-white rounded-2xl animate-pulse shadow-xl">
      <div class="flex items-center gap-3">
        <span class="material-icons text-4xl">warning</span>
        <div>
          <p class="font-bold text-lg">⚠️ Speed Limit Exceeded!</p>
          <p class="text-sm mt-1">Current: {{ displaySpeed }} km/h | Limit: {{ speedLimit }} km/h</p>
        </div>
      </div>
    </div>

    <!-- Modern Digital Speedometer -->
    <div class="relative flex flex-col items-center">
      <!-- Main Speed Display Card -->
      <div class="relative w-full max-w-2xl">
        <!-- Large Speed Display -->
        <div class="relative overflow-hidden bg-gradient-to-br from-white to-gray-50 rounded-3xl shadow-2xl p-6 sm:p-8 md:p-12 border-4"
             :class="isOverSpeed ? 'border-red-500' : 'border-blue-500'">
          
          <!-- Background Pattern -->
          <div class="absolute inset-0 opacity-5">
            <div class="absolute inset-0" style="background-image: radial-gradient(circle, #3D52A0 1px, transparent 1px); background-size: 20px 20px;"></div>
          </div>
          
          <!-- Content -->
          <div class="relative">
            <!-- GPS Status -->
            <div class="flex flex-wrap items-center justify-center gap-2 mb-5">
              <span class="material-icons text-2xl sm:text-3xl text-blue-500 animate-pulse">satellite_alt</span>
              <div class="flex items-center gap-2">
                <div class="w-2 h-2 bg-green-500 rounded-full animate-pulse"></div>
                <span class="text-xs sm:text-sm font-bold text-gray-600 uppercase tracking-wide">{{ gpsDiagnostics.method }}</span>
              </div>
              <span
                v-if="speedCalibrationPct !== 0"
                class="text-[11px] font-bold px-2.5 py-0.5 rounded-full bg-indigo-100 text-indigo-700 border border-indigo-200"
              >
                Gauge Sync {{ speedCalibrationPct > 0 ? '+' : '' }}{{ speedCalibrationPct }}%
              </span>
            </div>
            
            <!-- Speed Number -->
            <div class="text-center mb-5">
              <div class="inline-block">
                <p class="text-8xl sm:text-9xl md:text-[11rem] font-black leading-none tracking-tight tabular-nums"
                   :class="isOverSpeed ? 'text-red-600' : 'text-[#3D52A0]'">
                  {{ displaySpeed }}
                </p>
                <div class="flex items-center justify-center gap-2 mt-2">
                  <div class="h-1 w-14 rounded-full" :class="isOverSpeed ? 'bg-red-500' : 'bg-blue-500'"></div>
                  <p class="text-2xl sm:text-3xl md:text-4xl font-bold text-gray-600">km/h</p>
                  <div class="h-1 w-14 rounded-full" :class="isOverSpeed ? 'bg-red-500' : 'bg-blue-500'"></div>
                </div>
                <p v-if="speedCalibrationPct !== 0" class="text-xs font-semibold text-gray-500 mt-2">
                  Raw Satellite GPS: <span class="text-gray-700 font-bold">{{ Math.round(gpsDiagnostics.rawSpeedKmh || 0) }} km/h</span>
                </p>
              </div>
            </div>
            
            <!-- Status Badge -->
            <div class="flex justify-center mb-6">
              <div class="inline-flex items-center gap-3 px-6 sm:px-8 py-3.5 rounded-2xl shadow-lg"
                   :class="isOverSpeed ? 'bg-red-500' : 'bg-green-500'">
                <span class="material-icons text-2xl sm:text-3xl text-white">
                  {{ isOverSpeed ? 'warning' : 'check_circle' }}
                </span>
                <div class="text-white">
                  <p class="text-lg sm:text-xl font-black">{{ isOverSpeed ? 'OVER LIMIT' : 'SAFE SPEED' }}</p>
                  <p class="text-xs sm:text-sm opacity-90">{{ isOverSpeed ? 'Slow down!' : 'Within speed limit' }}</p>
                </div>
              </div>
            </div>
            
            <!-- Speed Progress Bar -->
            <div class="relative">
              <div class="flex items-center justify-between text-xs font-bold text-gray-500 mb-2">
                <span>0 km/h</span>
                <span class="text-orange-500">LIMIT: {{ speedLimit }} km/h</span>
                <span>120 km/h</span>
              </div>
              <div class="relative h-6 bg-gray-200 rounded-full overflow-hidden shadow-inner">
                <!-- Progress Fill -->
                <div class="absolute inset-y-0 left-0 rounded-full transition-all duration-300 ease-out"
                     :style="{ width: progressWidth }"
                     :class="isOverSpeed ? 'bg-gradient-to-r from-red-500 to-red-600' : 'bg-gradient-to-r from-green-500 to-blue-500'">
                  <div class="absolute inset-0 bg-white/20 animate-pulse"></div>
                </div>
                
                <!-- Speed Limit Marker -->
                <div class="absolute inset-y-0 w-1 bg-orange-500 shadow-lg"
                     :style="{ left: limitMarkerPosition }">
                  <div class="absolute -top-2 left-1/2 transform -translate-x-1/2 w-0 h-0 border-l-4 border-r-4 border-b-4 border-transparent border-b-orange-500"></div>
                </div>
              </div>
              
              <!-- Speed Scale -->
              <div class="flex justify-between mt-2">
                <div v-for="mark in [0, 20, 40, 60, 80, 100, 120]" :key="mark"
                     class="text-xs font-semibold"
                     :class="mark === speedLimit ? 'text-orange-500' : 'text-gray-400'">
                  {{ mark }}
                </div>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- Speedometer Gauge Calibration Card -->
      <div class="mt-6 w-full max-w-2xl bg-[#071E33]/90 border border-white/15 rounded-2xl p-4 sm:p-5 text-white shadow-xl">
        <div class="flex flex-wrap items-center justify-between gap-2 mb-3">
          <div class="flex items-center gap-2">
            <span class="material-icons text-emerald-400 text-xl">tune</span>
            <h4 class="font-bold text-sm sm:text-base">Speedometer Gauge Calibration</h4>
          </div>
          <span class="text-xs font-extrabold px-2.5 py-1 rounded-full"
                :class="speedCalibrationPct === 0 ? 'bg-emerald-500/20 text-emerald-300 border border-emerald-400/30' : 'bg-blue-500/25 text-blue-200 border border-blue-400/40'">
            {{ speedCalibrationPct === 0 ? 'True Satellite GPS (0%)' : `Gauge Sync (${speedCalibrationPct > 0 ? '+' : ''}${speedCalibrationPct}%)` }}
          </span>
        </div>

        <p class="text-xs text-white/70 leading-relaxed mb-3.5">
          Factory motorcycle speedometers are built to read <strong class="text-white">7–10% higher</strong> than true GPS satellite speed (UN ECE R39 safety margin — e.g. 65 km/h on the cluster is ~59–60 km/h actual ground speed). Choose <strong class="text-emerald-300">True GPS</strong> for satellite accuracy or <strong class="text-blue-300">Bike Gauge Sync</strong> to match your motorcycle cluster.
        </p>

        <!-- Quick Presets -->
        <div class="grid grid-cols-3 gap-2 mb-4">
          <button
            type="button"
            @click="applyPreset(0)"
            :class="[
              'py-2 px-2 rounded-xl text-xs font-bold border transition-all',
              speedCalibrationPct === 0
                ? 'bg-emerald-500/25 border-emerald-400 text-emerald-200 shadow-md'
                : 'bg-white/5 border-white/10 text-white/70 hover:bg-white/10'
            ]"
          >
            True GPS (0%)
          </button>
          <button
            type="button"
            @click="applyPreset(8)"
            :class="[
              'py-2 px-2 rounded-xl text-xs font-bold border transition-all',
              speedCalibrationPct === 8
                ? 'bg-blue-500/30 border-blue-400 text-blue-100 shadow-md'
                : 'bg-white/5 border-white/10 text-white/70 hover:bg-white/10'
            ]"
          >
            Bike Gauge (+8%)
          </button>
          <button
            type="button"
            @click="applyPreset(10)"
            :class="[
              'py-2 px-2 rounded-xl text-xs font-bold border transition-all',
              speedCalibrationPct === 10
                ? 'bg-indigo-500/30 border-indigo-400 text-indigo-100 shadow-md'
                : 'bg-white/5 border-white/10 text-white/70 hover:bg-white/10'
            ]"
          >
            Bike Gauge (+10%)
          </button>
        </div>

        <!-- Fine-Tune Slider -->
        <div class="space-y-1.5">
          <div class="flex items-center justify-between text-[11px] text-white/60 font-semibold">
            <span>-5%</span>
            <span class="text-white/90">Fine-Tune Offset: {{ speedCalibrationPct > 0 ? '+' : '' }}{{ speedCalibrationPct }}%</span>
            <span>+15%</span>
          </div>
          <input
            type="range"
            min="-5"
            max="15"
            step="1"
            :value="speedCalibrationPct"
            @input="onSliderChange"
            class="w-full h-2 rounded-lg appearance-none cursor-pointer accent-emerald-400 bg-white/15"
          />
        </div>
      </div>

      <!-- Speed Info Cards -->
      <div class="grid grid-cols-3 gap-3 sm:gap-4 mt-6 w-full max-w-md">
        <!-- Max Speed -->
        <div class="bg-gradient-to-br from-blue-500 to-blue-600 rounded-2xl p-4 sm:p-5 text-white text-center shadow-xl hover:shadow-2xl transition-all duration-300 transform hover:scale-105">
          <div class="bg-white/20 backdrop-blur-sm rounded-full w-11 h-11 flex items-center justify-center mx-auto mb-2">
            <span class="material-icons text-2xl">trending_up</span>
          </div>
          <p class="text-2xl sm:text-3xl font-black">{{ maxSpeed }}</p>
          <p class="text-xs opacity-90 font-semibold mt-1">Max Speed</p>
          <p class="text-[11px] opacity-70 mt-0.5">km/h</p>
        </div>

        <!-- Avg Speed -->
        <div class="bg-gradient-to-br from-green-500 to-green-600 rounded-2xl p-4 sm:p-5 text-white text-center shadow-xl hover:shadow-2xl transition-all duration-300 transform hover:scale-105">
          <div class="bg-white/20 backdrop-blur-sm rounded-full w-11 h-11 flex items-center justify-center mx-auto mb-2">
            <span class="material-icons text-2xl">speed</span>
          </div>
          <p class="text-2xl sm:text-3xl font-black">{{ avgSpeed }}</p>
          <p class="text-xs opacity-90 font-semibold mt-1">Avg Speed</p>
          <p class="text-[11px] opacity-70 mt-0.5">km/h</p>
        </div>

        <!-- Speed Limit -->
        <div class="bg-gradient-to-br from-orange-500 to-orange-600 rounded-2xl p-4 sm:p-5 text-white text-center shadow-xl hover:shadow-2xl transition-all duration-300 transform hover:scale-105">
          <div class="bg-white/20 backdrop-blur-sm rounded-full w-11 h-11 flex items-center justify-center mx-auto mb-2">
            <span class="material-icons text-2xl">warning</span>
          </div>
          <p class="text-2xl sm:text-3xl font-black">{{ speedLimit }}</p>
          <p class="text-xs opacity-90 font-semibold mt-1">Speed Limit</p>
          <p class="text-[11px] opacity-70 mt-0.5">km/h</p>
        </div>
      </div>

      <!-- GPS Data Info -->
      <div class="mt-6 w-full max-w-2xl p-4 bg-white/5 rounded-2xl border border-white/10 text-white/80">
        <div class="flex items-center justify-center gap-2 text-xs sm:text-sm">
          <span class="material-icons text-lg text-blue-400">info</span>
          <p class="font-medium">Zero-lag GNSS Doppler speed tracking with adaptive Kalman-style filtering</p>
        </div>
        <div class="flex flex-wrap items-center justify-center gap-4 mt-2 text-xs text-white/60">
          <div class="flex items-center gap-1">
            <span class="w-2 h-2 bg-emerald-400 rounded-full animate-pulse"></span>
            <span>Fresh Fix (0ms cache)</span>
          </div>
          <div class="flex items-center gap-1">
            <span class="material-icons text-sm">satellite_alt</span>
            <span>Doppler Velocity</span>
          </div>
          <div class="flex items-center gap-1">
            <span class="material-icons text-sm">tune</span>
            <span>Gauge Calibration</span>
          </div>
        </div>
      </div>
    </div>
  </section>
</template>

<script setup>
import { computed, watch } from 'vue';
import {
  speedCalibrationPct,
  setSpeedCalibrationPct,
  gpsDiagnostics
} from '../utils/gpsSpeedFilter';

const emit = defineEmits(['overspeed', 'calibration-changed']);

const props = defineProps({
  currentSpeed: {
    type: Number,
    required: true,
    default: 0
  },
  speedLimit: {
    type: Number,
    required: true,
    default: 80
  },
  speedHistory: {
    type: Array,
    default: () => []
  }
});

const applyPreset = (pct) => {
  const val = setSpeedCalibrationPct(pct);
  emit('calibration-changed', val);
};

const onSliderChange = (e) => {
  const val = setSpeedCalibrationPct(Number(e.target.value));
  emit('calibration-changed', val);
};

const signalQualityLabel = computed(() => {
  switch (gpsDiagnostics.value.quality) {
    case 'excellent': return 'STRONG LOCK';
    case 'good': return 'GOOD FIX';
    case 'fair': return 'FAIR SIGNAL';
    case 'poor': return 'WEAK GPS';
    default: return 'LIVE';
  }
});

const signalDotClass = computed(() => {
  switch (gpsDiagnostics.value.quality) {
    case 'excellent': return 'bg-emerald-400';
    case 'good': return 'bg-green-400';
    case 'fair': return 'bg-amber-400';
    case 'poor': return 'bg-red-400';
    default: return 'bg-green-400';
  }
});

// Display speed (rounded)
const displaySpeed = computed(() => {
  return Math.round(props.currentSpeed);
});

// Check if current speed exceeds the limit
const isOverSpeed = computed(() => {
  return props.currentSpeed > props.speedLimit;
});

// Calculate max speed from history
const maxSpeed = computed(() => {
  if (props.speedHistory.length === 0) return 0;
  return Math.round(Math.max(...props.speedHistory));
});

// Calculate average speed
const avgSpeed = computed(() => {
  if (props.speedHistory.length === 0) return 0;
  const sum = props.speedHistory.reduce((a, b) => a + b, 0);
  return Math.round(sum / props.speedHistory.length);
});

// Progress bar calculations
const maxSpeedDisplay = 120; // Max speed on gauge

const progressWidth = computed(() => {
  const percentage = Math.min((props.currentSpeed / maxSpeedDisplay) * 100, 100);
  return `${percentage}%`;
});

const limitMarkerPosition = computed(() => {
  const percentage = Math.min((props.speedLimit / maxSpeedDisplay) * 100, 100);
  return `${percentage}%`;
});

// Emit overspeed event when speed exceeds limit
watch(isOverSpeed, (newVal, oldVal) => {
  if (newVal && !oldVal) {
    emit('overspeed', {
      speed: props.currentSpeed,
      limit: props.speedLimit
    });
  }
});
</script>
