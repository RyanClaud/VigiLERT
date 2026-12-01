<template>
  <Teleport to="body">
    <transition name="rider-veil">
      <div
        v-if="active"
        class="fixed inset-0 z-[9998] pointer-events-none overflow-hidden flex items-center justify-center"
        aria-hidden="true"
      >
        <!-- Soft Translucent Atmospheric Backdrop -->
        <div class="absolute inset-0 bg-[#041423]/45 backdrop-blur-[5px]"></div>

        <!-- Subtle Emerald Ambient Glow Sweeping Across -->
        <div
          class="absolute top-1/2 -translate-y-1/2 w-[55vw] h-48 rounded-full blur-3xl opacity-35"
          :class="direction === 'forward' ? 'rider-glow-ltr' : 'rider-glow-rtl'"
          style="background: radial-gradient(circle, rgba(0,184,92,0.55) 0%, rgba(56,189,248,0.22) 55%, transparent 100%);"
        ></div>

        <!-- Soft Horizon Road Strip -->
        <div class="relative w-full h-44 flex flex-col items-center justify-center">
          <!-- Soft Dashed Glowing Road Horizon Line -->
          <div class="absolute left-0 right-0 top-[66%] h-[2px] bg-gradient-to-r from-transparent via-[#00B85C]/55 to-transparent"></div>
          <div
            class="absolute left-0 right-0 top-[66%] h-[2px] opacity-70"
            :class="direction === 'forward' ? 'rider-road-ltr' : 'rider-road-rtl'"
          ></div>

          <!-- Moving Motorcycle Rider + Soft Light Slipstream Trail -->
          <div
            :key="runId"
            class="absolute top-1/2 -translate-y-[62%] left-0 flex items-center"
            :class="direction === 'forward' ? 'rider-cross-ltr' : 'rider-cross-rtl'"
          >
            <div
              class="relative flex items-center"
              :style="{ transform: direction === 'backward' ? 'scaleX(-1)' : 'scaleX(1)' }"
            >
              <!-- Soft Glowing Speed Slipstream Ribbon Behind the Bike -->
              <div class="relative -mr-9 flex flex-col gap-1.5 items-end opacity-85">
                <div class="w-40 sm:w-56 h-[3px] rounded-full bg-gradient-to-l from-[#70E34A] via-[#00B85C]/50 to-transparent blur-[0.5px]"></div>
                <div class="w-28 sm:w-44 h-[2px] rounded-full bg-gradient-to-l from-[#38BDF8]/90 via-[#00B85C]/35 to-transparent"></div>
                <div class="w-20 sm:w-32 h-[2px] rounded-full bg-gradient-to-l from-[#70E34A]/80 via-[#00B85C]/25 to-transparent"></div>
              </div>

              <!-- Sport Motorcycle & Smart Helmet Rider SVG -->
              <svg
                class="w-40 h-28 sm:w-48 sm:h-32 rider-soft-bob drop-shadow-[0_12px_24px_rgba(0,184,92,0.45)]"
                viewBox="0 0 260 185"
                fill="none"
                xmlns="http://www.w3.org/2000/svg"
              >
                <defs>
                  <linearGradient id="trBikeGrad" x1="0" y1="0" x2="1" y2="1">
                    <stop offset="0%" stop-color="#70E34A"/>
                    <stop offset="55%" stop-color="#00B85C"/>
                    <stop offset="100%" stop-color="#056839"/>
                  </linearGradient>
                  <linearGradient id="trBeamGrad" x1="0" y1="0.5" x2="1" y2="0.5">
                    <stop offset="0%" stop-color="#A7F3D0" stop-opacity="0.72"/>
                    <stop offset="50%" stop-color="#34D399" stop-opacity="0.22"/>
                    <stop offset="100%" stop-color="#34D399" stop-opacity="0"/>
                  </linearGradient>
                  <linearGradient id="trSuitGrad" x1="0" y1="0" x2="1" y2="1">
                    <stop offset="0%" stop-color="#1E3A5F"/>
                    <stop offset="100%" stop-color="#0B1D33"/>
                  </linearGradient>
                </defs>

                <!-- Soft Forward Headlight Cone -->
                <polygon points="203,95 258,76 258,122" fill="url(#trBeamGrad)" />

                <!-- Soft Tire Contact Shadow -->
                <ellipse cx="125" cy="168" rx="82" ry="6" fill="#00B85C" fill-opacity="0.22" />

                <!-- Rear Wheel -->
                <g transform="translate(64, 140)">
                  <g class="tr-wheel-spin">
                    <circle cx="0" cy="0" r="25" stroke="#0F172A" stroke-width="8" fill="none"/>
                    <circle cx="0" cy="0" r="19" stroke="#00B85C" stroke-width="2.4" fill="none"/>
                    <line x1="-18" y1="0" x2="18" y2="0" stroke="#70E34A" stroke-width="2"/>
                    <line x1="0" y1="-18" x2="0" y2="18" stroke="#70E34A" stroke-width="2"/>
                    <line x1="-12.5" y1="-12.5" x2="12.5" y2="12.5" stroke="#38BDF8" stroke-width="1.6"/>
                    <line x1="12.5" y1="-12.5" x2="-12.5" y2="12.5" stroke="#38BDF8" stroke-width="1.6"/>
                    <circle cx="0" cy="0" r="5.5" fill="#061B2B" stroke="#70E34A" stroke-width="2.2"/>
                  </g>
                </g>

                <!-- Front Wheel -->
                <g transform="translate(186, 140)">
                  <g class="tr-wheel-spin">
                    <circle cx="0" cy="0" r="25" stroke="#0F172A" stroke-width="8" fill="none"/>
                    <circle cx="0" cy="0" r="19" stroke="#00B85C" stroke-width="2.4" fill="none"/>
                    <line x1="-18" y1="0" x2="18" y2="0" stroke="#70E34A" stroke-width="2"/>
                    <line x1="0" y1="-18" x2="0" y2="18" stroke="#70E34A" stroke-width="2"/>
                    <line x1="-12.5" y1="-12.5" x2="12.5" y2="12.5" stroke="#38BDF8" stroke-width="1.6"/>
                    <line x1="12.5" y1="-12.5" x2="-12.5" y2="12.5" stroke="#38BDF8" stroke-width="1.6"/>
                    <circle cx="0" cy="0" r="5.5" fill="#061B2B" stroke="#70E34A" stroke-width="2.2"/>
                  </g>
                </g>

                <!-- Chassis & Forks -->
                <path d="M64 140 L108 126 L98 140 Z" fill="#334155" stroke="#64748B" stroke-width="1.4"/>
                <path d="M36 129 L98 136 L104 142 L34 136 Z" fill="#1E293B" stroke="#475569" stroke-width="1.4"/>
                <line x1="186" y1="140" x2="162" y2="82" stroke="#94A3B8" stroke-width="5.2" stroke-linecap="round"/>
                <line x1="186" y1="140" x2="168" y2="88" stroke="#38BDF8" stroke-width="1.8" stroke-linecap="round"/>

                <!-- Fairing & Tank -->
                <path d="M55 110 L92 104 L126 86 L172 82 L204 95 L186 116 L152 122 L126 136 L94 134 Z" fill="url(#trBikeGrad)" stroke="#A7F3D0" stroke-width="1.5" stroke-linejoin="round"/>
                <path d="M108 104 L158 92 L185 98 L146 114 Z" fill="#061B2B" stroke="#70E34A" stroke-width="1.2"/>
                <path d="M52 109 L60 106 L58 113 Z" fill="#EF4444" />
                <path d="M196 92 L205 95 L197 101 Z" fill="#ECFDF5" />
                <path d="M162 82 L182 68 L196 86 Z" fill="#38BDF8" fill-opacity="0.35" stroke="#7DD3FC" stroke-width="1.4"/>

                <!-- Rider Leaning Forward -->
                <path d="M98 98 L118 116 L104 134" stroke="#1E3A5F" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"/>
                <path d="M102 134 L115 136" stroke="#00B85C" stroke-width="4.5" stroke-linecap="round"/>
                <path d="M94 98 C96 75, 114 58, 132 58 L142 74 L114 102 Z" fill="url(#trSuitGrad)" stroke="#00B85C" stroke-width="1.8"/>
                <path d="M106 84 L128 66" stroke="#70E34A" stroke-width="2.8" stroke-linecap="round"/>
                <path d="M128 65 L146 80 L164 82" stroke="#1E3A5F" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"/>
                <circle cx="164" cy="82" r="4.2" fill="#00B85C"/>

                <!-- Smart Helmet -->
                <g transform="translate(136, 44)">
                  <path d="M-14 6 C-16 -8, -4 -16, 10 -14 C20 -12, 24 -2, 22 8 L4 12 Z" fill="#00B85C" stroke="#ECFDF5" stroke-width="1.6"/>
                  <path d="M8 -6 L22 0 L19 7 L6 4 Z" fill="#38BDF8" stroke="#E0F2FE" stroke-width="1"/>
                </g>
              </svg>
            </div>
          </div>

          <!-- Soft Floating Caption Pill Below Road Horizon -->
          <div class="absolute top-[74%] flex items-center gap-2 px-4 py-1.5 rounded-full bg-[#061B2B]/80 border border-[#00B85C]/35 backdrop-blur-md shadow-[0_8px_24px_rgba(0,0,0,0.45)] rider-caption-fade">
            <span class="w-2 h-2 rounded-full bg-[#70E34A] animate-pulse"></span>
            <span class="text-xs font-semibold tracking-wide text-white/90">{{ label }}</span>
          </div>
        </div>
      </div>
    </transition>
  </Teleport>
</template>

<script setup>
defineProps({
  active: { type: Boolean, default: false },
  direction: { type: String, default: 'forward' }, // 'forward' (L -> R) | 'backward' (R -> L)
  label: { type: String, default: 'Riding to Registration...' },
  runId: { type: Number, default: 0 }
});
</script>

<style scoped>
/* Soft Mist Backdrop Fade */
.rider-veil-enter-active {
  transition: opacity 0.24s cubic-bezier(0.22, 1, 0.36, 1);
}
.rider-veil-leave-active {
  transition: opacity 0.32s cubic-bezier(0.4, 0, 0.2, 1);
}
.rider-veil-enter-from,
.rider-veil-leave-to {
  opacity: 0;
}

/* Smooth Crossing Left -> Right (Login -> Register) */
@keyframes riderCrossLTR {
  0% {
    transform: translate3d(-42vw, -62%, 0) scale(0.95);
    opacity: 0;
  }
  14% {
    opacity: 1;
  }
  84% {
    opacity: 1;
  }
  100% {
    transform: translate3d(108vw, -62%, 0) scale(1.02);
    opacity: 0;
  }
}

/* Smooth Crossing Right -> Left (Register -> Login) */
@keyframes riderCrossRTL {
  0% {
    transform: translate3d(108vw, -62%, 0) scale(0.95);
    opacity: 0;
  }
  14% {
    opacity: 1;
  }
  84% {
    opacity: 1;
  }
  100% {
    transform: translate3d(-42vw, -62%, 0) scale(1.02);
    opacity: 0;
  }
}

.rider-cross-ltr {
  animation: riderCrossLTR 0.88s cubic-bezier(0.32, 0.08, 0.24, 1) forwards;
  will-change: transform, opacity;
}

.rider-cross-rtl {
  animation: riderCrossRTL 0.88s cubic-bezier(0.32, 0.08, 0.24, 1) forwards;
  will-change: transform, opacity;
}

/* Soft Glow Sweep */
@keyframes riderGlowLTR {
  0%   { transform: translate3d(-65vw, -50%, 0); }
  100% { transform: translate3d(75vw, -50%, 0); }
}
@keyframes riderGlowRTL {
  0%   { transform: translate3d(75vw, -50%, 0); }
  100% { transform: translate3d(-65vw, -50%, 0); }
}

.rider-glow-ltr {
  animation: riderGlowLTR 0.88s cubic-bezier(0.32, 0.08, 0.24, 1) forwards;
}
.rider-glow-rtl {
  animation: riderGlowRTL 0.88s cubic-bezier(0.32, 0.08, 0.24, 1) forwards;
}

/* Spinning Wheels */
@keyframes trWheelSpin {
  from { transform: rotate(0deg); }
  to   { transform: rotate(360deg); }
}
.tr-wheel-spin {
  animation: trWheelSpin 0.34s linear infinite;
}

/* Gentle Suspension Glide */
@keyframes riderSoftBob {
  0%, 100% { transform: translateY(0px) rotate(-0.6deg); }
  50%      { transform: translateY(-3px) rotate(0.4deg); }
}
.rider-soft-bob {
  animation: riderSoftBob 0.42s ease-in-out infinite;
}

/* Soft Road Dashed Shimmer */
.rider-road-ltr {
  background-image: repeating-linear-gradient(90deg, rgba(112,227,74,0.8) 0px, rgba(112,227,74,0.8) 26px, transparent 26px, transparent 52px);
  background-size: 52px 2px;
  animation: roadScrollLTR 0.35s linear infinite;
}
.rider-road-rtl {
  background-image: repeating-linear-gradient(90deg, rgba(112,227,74,0.8) 0px, rgba(112,227,74,0.8) 26px, transparent 26px, transparent 52px);
  background-size: 52px 2px;
  animation: roadScrollRTL 0.35s linear infinite;
}
@keyframes roadScrollLTR {
  from { background-position: 0 0; }
  to   { background-position: -52px 0; }
}
@keyframes roadScrollRTL {
  from { background-position: 0 0; }
  to   { background-position: 52px 0; }
}

/* Caption Soft Fade */
@keyframes riderCaptionFade {
  0%   { opacity: 0; transform: translateY(6px); }
  20%  { opacity: 1; transform: translateY(0); }
  80%  { opacity: 1; transform: translateY(0); }
  100% { opacity: 0; transform: translateY(-4px); }
}
.rider-caption-fade {
  animation: riderCaptionFade 0.88s ease-in-out forwards;
}
</style>
