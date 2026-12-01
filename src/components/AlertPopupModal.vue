<template>
  <Teleport to="body">
    <transition name="alert-backdrop">
      <div
        v-if="visible && alert"
        class="fixed inset-0 z-[10000] flex items-center justify-center p-4 bg-black/80 backdrop-blur-md"
        @click.self="$emit('dismiss')"
      >
        <div
          :key="alert.timestamp || alert.message"
          class="alert-pop-card relative w-full max-w-md rounded-3xl p-6 text-center overflow-hidden border-2"
          :class="[theme.cardBg, theme.borderClass, theme.shadowClass]"
        >
          <!-- Animated Shimmer Accent Bar (Top) -->
          <div class="absolute top-0 inset-x-0 h-1.5 overflow-hidden">
            <div class="w-full h-full alert-shimmer-bar" :class="theme.barGradient"></div>
          </div>

          <!-- Ambient Radial Glow -->
          <div
            class="absolute -top-24 left-1/2 -translate-x-1/2 w-64 h-64 rounded-full blur-3xl pointer-events-none opacity-35"
            :class="theme.glowBg"
          ></div>

          <!-- Close Button (Top Right) -->
          <button
            type="button"
            @click="$emit('dismiss')"
            class="absolute top-4 right-4 z-20 w-8 h-8 rounded-full bg-white/10 hover:bg-white/20 text-white/75 hover:text-white flex items-center justify-center transition-all hover:scale-110 active:scale-95"
            title="Dismiss Alert"
          >
            <span class="material-icons text-base">close</span>
          </button>

          <div class="relative z-10">
            <!-- Pop-Out Animated Icon with Dual Expanding Shockwave Rings -->
            <div class="relative w-20 h-20 mx-auto mb-4 flex items-center justify-center">
              <div class="alert-shockwave-1 absolute inset-0 rounded-full" :class="theme.ringBg"></div>
              <div class="alert-shockwave-2 absolute inset-0 rounded-full" :class="theme.ringBg"></div>
              <div
                class="alert-icon-pop relative w-20 h-20 rounded-full border-2 flex items-center justify-center shadow-2xl"
                :class="[theme.iconCircle, theme.iconBorder]"
              >
                <span class="material-icons text-4xl text-white" :class="theme.isUrgent ? 'animate-bounce' : ''">
                  {{ theme.icon }}
                </span>
              </div>
            </div>

            <!-- Category Badge Pill -->
            <div
              class="inline-flex items-center gap-1.5 px-3 py-1 rounded-full text-[11px] font-black uppercase tracking-widest border mb-2.5"
              :class="theme.pillClass"
            >
              <span class="w-2 h-2 rounded-full" :class="[theme.dotBg, theme.isUrgent ? 'animate-ping' : '']"></span>
              <span>{{ theme.badgeLabel }}</span>
            </div>

            <!-- Main Alert Title -->
            <h3 class="text-xl sm:text-2xl font-black text-white tracking-tight leading-snug mb-1.5">
              {{ cleanTitle }}
            </h3>

            <!-- Alert Details / Description -->
            <p v-if="alert.details" class="text-white/85 text-sm font-medium leading-relaxed mb-4 break-words">
              {{ alert.details }}
            </p>
            <p v-else class="text-white/75 text-sm font-medium leading-relaxed mb-4">
              {{ theme.defaultDesc }}
            </p>

            <!-- Structured Telemetry Details Box -->
            <div class="bg-[#061B2B]/90 border rounded-2xl p-3.5 mb-5 text-left space-y-2 text-xs" :class="theme.boxBorder">
              <div v-if="riderName" class="flex items-center justify-between">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm" :class="theme.accentText">two_wheeler</span>
                  Monitored Rider
                </span>
                <span class="text-white font-bold">{{ riderName }}</span>
              </div>

              <div class="flex items-center justify-between" :class="riderName ? 'border-t border-white/10 pt-2' : ''">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm" :class="theme.accentText">schedule</span>
                  Time Detected
                </span>
                <span class="text-white font-bold font-mono">{{ alert.time || currentTimeStr }}</span>
              </div>

              <div class="flex items-center justify-between border-t border-white/10 pt-2">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm" :class="theme.accentText">priority_high</span>
                  Alert Severity
                </span>
                <span class="px-2.5 py-0.5 rounded-full text-[10px] font-black uppercase border" :class="theme.severityClass">
                  {{ severityText }}
                </span>
              </div>

              <div v-if="effectiveLat && effectiveLng" class="flex items-center justify-between border-t border-white/10 pt-2">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm text-[#00B85C]">place</span>
                  GPS Location
                </span>
                <a
                  :href="`https://www.google.com/maps?q=${effectiveLat},${effectiveLng}`"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="text-[#70E34A] hover:underline font-mono font-semibold inline-flex items-center gap-1"
                >
                  <span>{{ Number(effectiveLat).toFixed(4) }}, {{ Number(effectiveLng).toFixed(4) }}</span>
                  <span class="material-icons text-xs">open_in_new</span>
                </a>
              </div>
            </div>

            <!-- Action Buttons -->
            <div class="flex flex-col gap-2.5">
              <!-- Google Maps / 911 Row for Critical Crash or Emergency -->
              <div v-if="(normalizedType === 'crash' || normalizedType === 'danger') && (effectiveLat && effectiveLng)" class="grid grid-cols-2 gap-2">
                <a
                  :href="`https://www.google.com/maps?q=${effectiveLat},${effectiveLng}`"
                  target="_blank"
                  rel="noopener noreferrer"
                  class="py-2.5 px-3 rounded-xl bg-blue-600 hover:bg-blue-700 text-white font-bold text-xs uppercase tracking-wider shadow-lg transition-all flex items-center justify-center gap-1.5"
                >
                  <span class="material-icons text-sm">navigation</span>
                  <span>View Map</span>
                </a>
                <a
                  href="tel:911"
                  class="py-2.5 px-3 rounded-xl bg-red-700 hover:bg-red-800 text-white font-bold text-xs uppercase tracking-wider shadow-lg transition-all flex items-center justify-center gap-1.5"
                >
                  <span class="material-icons text-sm">phone</span>
                  <span>Call 911</span>
                </a>
              </div>

              <!-- Primary Action Row: Mute Alarm + Dismiss -->
              <div class="flex flex-col sm:flex-row gap-2.5">
                <button
                  v-if="theme.isUrgent"
                  type="button"
                  @click="$emit('mute', alert)"
                  class="flex-1 py-3 px-4 rounded-xl bg-gradient-to-r from-red-600 to-rose-700 hover:from-red-700 hover:to-rose-800 text-white font-bold text-xs sm:text-sm uppercase tracking-wider shadow-lg shadow-red-600/30 transition-all hover:scale-[1.02] active:scale-95 flex items-center justify-center gap-1.5"
                >
                  <span class="material-icons text-base">volume_off</span>
                  <span>Mute Alarm</span>
                </button>
                <button
                  type="button"
                  @click="$emit('dismiss', alert)"
                  class="flex-1 py-3 px-4 rounded-xl font-bold text-xs sm:text-sm uppercase tracking-wider shadow-lg transition-all hover:scale-[1.02] active:scale-95 flex items-center justify-center gap-1.5 text-white"
                  :class="theme.dismissBtn"
                >
                  <span class="material-icons text-base">check_circle</span>
                  <span>{{ theme.isUrgent ? 'Dismiss Alert' : 'OK, Got It' }}</span>
                </button>
              </div>
            </div>
          </div>
        </div>
      </div>
    </transition>
  </Teleport>
</template>

<script setup>
import { computed } from 'vue';

const props = defineProps({
  visible: { type: Boolean, default: false },
  alert: { type: Object, default: null },
  location: { type: Object, default: () => ({ lat: null, lng: null }) },
  riderName: { type: String, default: '' }
});

defineEmits(['dismiss', 'mute']);

const currentTimeStr = computed(() => new Date().toLocaleTimeString());

const normalizedType = computed(() => {
  const raw = String(props.alert?.type || 'info').toLowerCase();
  const msg = String(props.alert?.message || '').toLowerCase();
  if (raw === 'crash' || msg.includes('crash')) return 'crash';
  if (raw === 'theft' || msg.includes('anti-theft') || msg.includes('theft')) return 'theft';
  if (raw === 'alcohol' || msg.includes('alcohol') || msg.includes('drowsiness')) return 'alcohol';
  if (raw === 'helmet' || msg.includes('helmet removed')) return 'helmet';
  if (raw === 'speed' || msg.includes('speed limit') || msg.includes('overspeed')) return 'speed';
  if (raw === 'danger' || msg.includes('sos')) return 'danger';
  if (raw === 'warning') return 'warning';
  if (raw === 'success') return 'success';
  return 'info';
});

const cleanTitle = computed(() => {
  return (props.alert?.message || 'Safety Alert').replace(/^\?\?\s*/, '').replace(/^\?\s*/, '');
});

const effectiveLat = computed(() => props.alert?.lat || props.location?.lat || null);
const effectiveLng = computed(() => props.alert?.lng || props.location?.lng || null);

const severityText = computed(() => {
  if (props.alert?.severity) {
    const lvl = props.alert?.level ? ` • Level ${props.alert.level}` : '';
    return `${String(props.alert.severity).toUpperCase()}${lvl}`;
  }
  switch (normalizedType.value) {
    case 'crash':
    case 'danger':
      return 'CRITICAL';
    case 'theft':
    case 'alcohol':
    case 'helmet':
      return 'HIGH PRIORITY';
    case 'speed':
    case 'warning':
      return 'WARNING';
    default:
      return 'INFO';
  }
});

const theme = computed(() => {
  switch (normalizedType.value) {
    case 'crash':
      return {
        isUrgent: true,
        icon: 'car_crash',
        badgeLabel: 'Critical Crash Detected',
        defaultDesc: 'Impact or severe vehicle tilt detected! Ignition has been cut off automatically.',
        cardBg: 'bg-gradient-to-b from-[#2A0B10] via-[#171222] to-[#081322]',
        borderClass: 'border-red-500/90',
        shadowClass: 'shadow-[0_0_60px_rgba(239,68,68,0.55)]',
        barGradient: 'bg-gradient-to-r from-red-600 via-rose-400 to-red-600',
        glowBg: 'bg-red-600',
        ringBg: 'bg-red-500/40',
        iconCircle: 'bg-gradient-to-br from-red-500 to-rose-700',
        iconBorder: 'border-red-300',
        pillClass: 'bg-red-500/20 border-red-400/50 text-red-300',
        dotBg: 'bg-red-400',
        boxBorder: 'border-red-500/35',
        accentText: 'text-red-400',
        severityClass: 'bg-red-500/25 text-red-300 border-red-400/40',
        dismissBtn: 'bg-white/15 hover:bg-white/25 border border-white/25'
      };
    case 'theft':
      return {
        isUrgent: true,
        icon: 'security',
        badgeLabel: 'Anti-Theft Security Breach',
        defaultDesc: 'Unauthorized movement detected on the parked motorcycle!',
        cardBg: 'bg-gradient-to-b from-[#251508] via-[#141C2E] to-[#081322]',
        borderClass: 'border-orange-500/90',
        shadowClass: 'shadow-[0_0_55px_rgba(249,115,22,0.5)]',
        barGradient: 'bg-gradient-to-r from-orange-500 via-amber-400 to-red-500',
        glowBg: 'bg-orange-500',
        ringBg: 'bg-orange-500/40',
        iconCircle: 'bg-gradient-to-br from-orange-500 to-red-600',
        iconBorder: 'border-orange-300',
        pillClass: 'bg-orange-500/20 border-orange-400/50 text-orange-300',
        dotBg: 'bg-orange-400',
        boxBorder: 'border-orange-500/35',
        accentText: 'text-orange-400',
        severityClass: 'bg-orange-500/25 text-orange-300 border-orange-400/40',
        dismissBtn: 'bg-gradient-to-r from-orange-500 to-amber-600 hover:from-orange-600 hover:to-amber-700'
      };
    case 'alcohol':
      return {
        isUrgent: true,
        icon: 'local_bar',
        badgeLabel: 'Alcohol & Drowsiness Lock',
        defaultDesc: 'Alcohol vapor detected on the rider! Engine ignition is automatically locked for safety.',
        cardBg: 'bg-gradient-to-b from-[#270D1A] via-[#171528] to-[#081322]',
        borderClass: 'border-rose-500/90',
        shadowClass: 'shadow-[0_0_55px_rgba(244,63,94,0.5)]',
        barGradient: 'bg-gradient-to-r from-rose-500 via-amber-400 to-red-500',
        glowBg: 'bg-rose-500',
        ringBg: 'bg-rose-500/40',
        iconCircle: 'bg-gradient-to-br from-rose-500 to-red-700',
        iconBorder: 'border-rose-300',
        pillClass: 'bg-rose-500/20 border-rose-400/50 text-rose-300',
        dotBg: 'bg-rose-400',
        boxBorder: 'border-rose-500/35',
        accentText: 'text-rose-400',
        severityClass: 'bg-rose-500/25 text-rose-300 border-rose-400/40',
        dismissBtn: 'bg-white/15 hover:bg-white/25 border border-white/25'
      };
    case 'helmet':
      return {
        isUrgent: true,
        icon: 'sports_motorsports',
        badgeLabel: 'Helmet Safety Interlock',
        defaultDesc: 'Rider removed the smart helmet. Engine ignition has been stopped for safety.',
        cardBg: 'bg-gradient-to-b from-[#291111] via-[#171728] to-[#081322]',
        borderClass: 'border-red-500/85',
        shadowClass: 'shadow-[0_0_50px_rgba(239,68,68,0.45)]',
        barGradient: 'bg-gradient-to-r from-red-500 via-amber-400 to-red-500',
        glowBg: 'bg-red-500',
        ringBg: 'bg-red-500/35',
        iconCircle: 'bg-gradient-to-br from-red-500 to-orange-600',
        iconBorder: 'border-red-300',
        pillClass: 'bg-red-500/20 border-red-400/50 text-red-300',
        dotBg: 'bg-red-400',
        boxBorder: 'border-red-500/35',
        accentText: 'text-red-400',
        severityClass: 'bg-red-500/25 text-red-300 border-red-400/40',
        dismissBtn: 'bg-gradient-to-r from-red-500 to-orange-600 hover:from-red-600 hover:to-orange-700'
      };
    case 'speed':
      return {
        isUrgent: true,
        icon: 'speed',
        badgeLabel: 'Speed Limit Exceeded',
        defaultDesc: 'Current riding speed has exceeded the configured safety speed threshold!',
        cardBg: 'bg-gradient-to-b from-[#261B07] via-[#151D2D] to-[#081322]',
        borderClass: 'border-amber-400/90',
        shadowClass: 'shadow-[0_0_50px_rgba(245,158,11,0.45)]',
        barGradient: 'bg-gradient-to-r from-amber-400 via-orange-500 to-red-500',
        glowBg: 'bg-amber-500',
        ringBg: 'bg-amber-400/35',
        iconCircle: 'bg-gradient-to-br from-amber-500 to-orange-600',
        iconBorder: 'border-amber-200',
        pillClass: 'bg-amber-500/20 border-amber-400/50 text-amber-300',
        dotBg: 'bg-amber-400',
        boxBorder: 'border-amber-500/35',
        accentText: 'text-amber-400',
        severityClass: 'bg-amber-500/25 text-amber-300 border-amber-400/40',
        dismissBtn: 'bg-gradient-to-r from-amber-500 to-orange-600 hover:from-amber-600 hover:to-orange-700'
      };
    case 'danger':
      return {
        isUrgent: true,
        icon: 'emergency',
        badgeLabel: 'Emergency Alert',
        defaultDesc: 'High-priority emergency safety alert requires immediate attention.',
        cardBg: 'bg-gradient-to-b from-[#2A0B10] via-[#171222] to-[#081322]',
        borderClass: 'border-red-500/90',
        shadowClass: 'shadow-[0_0_55px_rgba(239,68,68,0.5)]',
        barGradient: 'bg-gradient-to-r from-red-500 via-rose-400 to-red-600',
        glowBg: 'bg-red-500',
        ringBg: 'bg-red-500/40',
        iconCircle: 'bg-gradient-to-br from-red-500 to-rose-700',
        iconBorder: 'border-red-300',
        pillClass: 'bg-red-500/20 border-red-400/50 text-red-300',
        dotBg: 'bg-red-400',
        boxBorder: 'border-red-500/35',
        accentText: 'text-red-400',
        severityClass: 'bg-red-500/25 text-red-300 border-red-400/40',
        dismissBtn: 'bg-white/15 hover:bg-white/25 border border-white/25'
      };
    case 'warning':
      return {
        isUrgent: true,
        icon: 'warning',
        badgeLabel: 'Safety Warning',
        defaultDesc: 'Attention required regarding rider or vehicle safety status.',
        cardBg: 'bg-gradient-to-b from-[#261B07] via-[#151D2D] to-[#081322]',
        borderClass: 'border-amber-400/85',
        shadowClass: 'shadow-[0_0_45px_rgba(245,158,11,0.4)]',
        barGradient: 'bg-gradient-to-r from-amber-400 via-yellow-300 to-orange-500',
        glowBg: 'bg-amber-500',
        ringBg: 'bg-amber-400/35',
        iconCircle: 'bg-gradient-to-br from-amber-500 to-orange-600',
        iconBorder: 'border-amber-200',
        pillClass: 'bg-amber-500/20 border-amber-400/50 text-amber-300',
        dotBg: 'bg-amber-400',
        boxBorder: 'border-amber-500/35',
        accentText: 'text-amber-400',
        severityClass: 'bg-amber-500/25 text-amber-300 border-amber-400/40',
        dismissBtn: 'bg-gradient-to-r from-amber-500 to-orange-600 hover:from-amber-600 hover:to-orange-700'
      };
    case 'success':
      return {
        isUrgent: false,
        icon: 'check_circle',
        badgeLabel: 'Safety Status Confirmed',
        defaultDesc: 'System status updated successfully.',
        cardBg: 'bg-gradient-to-b from-[#07261A] via-[#0B2036] to-[#061524]',
        borderClass: 'border-[#00B85C]/80',
        shadowClass: 'shadow-[0_0_45px_rgba(0,184,92,0.35)]',
        barGradient: 'bg-gradient-to-r from-[#70E34A] via-[#00B85C] to-emerald-400',
        glowBg: 'bg-[#00B85C]',
        ringBg: 'bg-[#00B85C]/30',
        iconCircle: 'bg-gradient-to-br from-[#00B85C] to-[#087A45]',
        iconBorder: 'border-emerald-300',
        pillClass: 'bg-[#00B85C]/20 border-[#00B85C]/50 text-emerald-300',
        dotBg: 'bg-[#00B85C]',
        boxBorder: 'border-[#00B85C]/35',
        accentText: 'text-[#00B85C]',
        severityClass: 'bg-emerald-500/20 text-emerald-300 border-emerald-400/40',
        dismissBtn: 'bg-gradient-to-r from-[#00B85C] to-[#087A45] hover:from-[#00c965] hover:to-[#0a8c4f]'
      };
    default:
      return {
        isUrgent: false,
        icon: 'notifications_active',
        badgeLabel: 'System Alert Detail',
        defaultDesc: 'Telemetry notification recorded by VigiLERT.',
        cardBg: 'bg-gradient-to-b from-[#0A1F3C] via-[#0C1B30] to-[#061322]',
        borderClass: 'border-blue-400/75',
        shadowClass: 'shadow-[0_0_45px_rgba(59,130,246,0.35)]',
        barGradient: 'bg-gradient-to-r from-blue-400 via-cyan-400 to-indigo-500',
        glowBg: 'bg-blue-500',
        ringBg: 'bg-blue-400/30',
        iconCircle: 'bg-gradient-to-br from-blue-500 to-indigo-600',
        iconBorder: 'border-blue-300',
        pillClass: 'bg-blue-500/20 border-blue-400/50 text-blue-300',
        dotBg: 'bg-blue-400',
        boxBorder: 'border-blue-500/35',
        accentText: 'text-blue-400',
        severityClass: 'bg-blue-500/20 text-blue-300 border-blue-400/40',
        dismissBtn: 'bg-gradient-to-r from-blue-600 to-indigo-600 hover:from-blue-700 hover:to-indigo-700'
      };
  }
});
</script>

<style scoped>
/* Backdrop Fade Transition */
.alert-backdrop-enter-active {
  transition: opacity 0.22s ease-out;
}
.alert-backdrop-leave-active {
  transition: opacity 0.18s ease-in;
}
.alert-backdrop-enter-from,
.alert-backdrop-leave-to {
  opacity: 0;
}

/* Dramatic Spring Pop-Out Card Animation */
@keyframes alertCardPopOut {
  0% {
    opacity: 0;
    transform: scale(0.62) translateY(36px);
  }
  55% {
    opacity: 1;
    transform: scale(1.045) translateY(-4px);
  }
  78% {
    transform: scale(0.985) translateY(1px);
  }
  100% {
    opacity: 1;
    transform: scale(1) translateY(0);
  }
}

.alert-pop-card {
  animation: alertCardPopOut 0.44s cubic-bezier(0.34, 1.56, 0.64, 1) forwards;
}

/* Icon Pop-In Spin */
@keyframes alertIconBurst {
  0% {
    transform: scale(0.35) rotate(-18deg);
    opacity: 0;
  }
  65% {
    transform: scale(1.12) rotate(6deg);
    opacity: 1;
  }
  100% {
    transform: scale(1) rotate(0deg);
    opacity: 1;
  }
}

.alert-icon-pop {
  animation: alertIconBurst 0.52s cubic-bezier(0.34, 1.56, 0.64, 1) 0.06s both;
}

/* Expanding Dual Shockwave Rings */
@keyframes alertShockwave {
  0% {
    transform: scale(0.85);
    opacity: 0.8;
  }
  100% {
    transform: scale(1.95);
    opacity: 0;
  }
}

.alert-shockwave-1 {
  animation: alertShockwave 1.5s cubic-bezier(0.16, 1, 0.3, 1) infinite;
}

.alert-shockwave-2 {
  animation: alertShockwave 1.5s cubic-bezier(0.16, 1, 0.3, 1) 0.55s infinite;
}

/* Top Accent Shimmer */
@keyframes shimmerSlide {
  0% { background-position: -200% 0; }
  100% { background-position: 200% 0; }
}

.alert-shimmer-bar {
  background-size: 200% 100%;
  animation: shimmerSlide 2.2s linear infinite;
}
</style>
