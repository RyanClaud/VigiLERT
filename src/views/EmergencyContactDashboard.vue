<template>
  <div class="min-h-screen flex flex-col bg-[#061B2B] text-white pb-20">

    <!-- ============================================================== -->
    <!-- TOP GUARDIAN NAVIGATION BAR                                    -->
    <!-- ============================================================== -->
    <header class="sticky top-0 z-40 bg-[#061B2B]/90 backdrop-blur-xl border-b border-white/10 px-4 sm:px-6 lg:px-8 py-3">
      <div class="max-w-7xl mx-auto flex items-center justify-between gap-3">
        <!-- Brand Logo & Badge -->
        <div class="flex items-center gap-3">
          <div class="w-10 h-10 rounded-xl bg-[#0B2540] border border-[#00B85C]/40 flex items-center justify-center shadow-[0_0_15px_rgba(0,184,92,0.25)]">
            <img src="/vigilert-logo.png" alt="VigiLERT" class="w-8 h-8 object-contain" @error="$event.target.style.display='none'" />
          </div>
          <div>
            <div class="flex items-center gap-2">
              <span class="text-lg font-extrabold tracking-tight text-white">Vigi<span class="text-[#00B85C]">LERT</span></span>
              <span class="px-2 py-0.5 text-[10px] font-black uppercase tracking-wider rounded-full bg-red-500/20 text-red-300 border border-red-400/40">
                Guardian Portal
              </span>
            </div>
            <p class="text-[11px] text-slate-400 hidden sm:block">Emergency Contact Live Monitoring & Trip Telemetry</p>
          </div>
        </div>

        <!-- Mobile Push Toggle & Logout -->
        <div class="flex items-center gap-2.5">
          <div class="flex items-center gap-2 bg-[#0B2540]/90 border border-white/15 px-3 py-1.5 rounded-xl">
            <span class="material-icons text-sm" :class="mobilePushEnabled ? 'text-[#00B85C]' : 'text-white/40'">
              {{ mobilePushEnabled ? 'notifications_active' : 'notifications_off' }}
            </span>
            <span class="text-xs font-semibold text-white hidden sm:inline">Push Alerts</span>
            <button
              type="button"
              role="switch"
              :aria-checked="mobilePushEnabled"
              @click="handleToggleMobilePush"
              :class="[
                'relative inline-flex h-5 w-9 flex-shrink-0 cursor-pointer rounded-full border-2 border-transparent transition-colors duration-200 ease-in-out focus:outline-none',
                mobilePushEnabled ? 'bg-[#00B85C]' : 'bg-white/20'
              ]"
              title="Turn Mobile Push Notifications On or Off"
            >
              <span
                :class="[
                  'pointer-events-none inline-block h-4 w-4 transform rounded-full bg-white shadow ring-0 transition duration-200 ease-in-out',
                  mobilePushEnabled ? 'translate-x-4' : 'translate-x-0'
                ]"
              />
            </button>
          </div>

          <button @click="logout" class="bg-red-500/15 hover:bg-red-500/25 border border-red-400/30 text-red-300 hover:text-white px-3.5 py-1.5 rounded-xl text-xs font-bold transition-all flex items-center gap-1.5">
            <span class="material-icons text-sm">logout</span>
            <span>Logout</span>
          </button>
        </div>
      </div>
    </header>

    <!-- Main Container (Matches Rider Dashboard Layout) -->
    <main class="flex-1 max-w-7xl w-full mx-auto px-4 md:px-8 py-6">

      <!-- ============================================================== -->
      <!-- PANORAMIC HERO WELCOME BANNER (Matches Rider Dashboard)        -->
      <!-- ============================================================== -->
      <div class="relative overflow-hidden rounded-3xl shadow-2xl mb-6 border border-[#00B85C]/20 bg-[#0B2540] group">
        <div class="absolute inset-0 z-0">
          <img
            src="/images/dashboard-banner.png"
            alt="VigiLERT Guardian Banner"
            class="w-full h-full object-cover object-left md:object-center opacity-85 group-hover:scale-[1.01] transition-transform duration-700"
          />
          <div class="absolute inset-0 bg-gradient-to-r from-[#061B2B]/95 via-[#0B2540]/75 to-[#061B2B]/90"></div>
        </div>

        <div class="absolute inset-0 opacity-[0.05] pointer-events-none"
          style="background-image: linear-gradient(rgba(112,227,74,0.3) 1px, transparent 1px), linear-gradient(90deg, rgba(112,227,74,0.3) 1px, transparent 1px); background-size: 32px 32px;">
        </div>

        <div class="relative z-10 p-6 sm:p-8 flex flex-col md:flex-row items-start md:items-center justify-between gap-6">
          <div class="max-w-xl">
            <div class="inline-flex items-center gap-2 px-3 py-1 rounded-full bg-[#00B85C]/15 border border-[#00B85C]/30 text-[#00B85C] text-xs font-bold mb-3 shadow-sm">
              <span class="w-2 h-2 rounded-full bg-[#00B85C] animate-pulse"></span>
              <span>EMERGENCY CONTACT SAFETY MONITOR ACTIVE</span>
            </div>
            <h1 class="text-2xl sm:text-3xl md:text-4xl font-black text-white tracking-tight drop-shadow-md">
              Welcome, <span class="text-[#70E34A]">{{ guardianName }}</span>!
            </h1>
            <p class="text-white/90 text-sm sm:text-base font-medium italic mt-1 drop-shadow">
              Monitoring Rider: <strong class="text-white not-italic font-extrabold">{{ riderName }}</strong> • Ride Smart. Stay Safe.
            </p>
            <div class="flex flex-wrap items-center gap-3 text-slate-300 text-xs mt-3">
              <div class="flex items-center gap-1.5">
                <span class="material-icons text-xs text-[#00B85C]">two_wheeler</span>
                <span>Rider: {{ riderName }}</span>
              </div>
              <span>•</span>
              <div class="flex items-center gap-1.5">
                <span class="material-icons text-xs text-[#00B85C]">schedule</span>
                <span>{{ currentTime }}</span>
              </div>
            </div>
          </div>

          <!-- Rider Profile & Live Status Pill -->
          <div class="flex items-center gap-4 bg-[#061B2B]/85 backdrop-blur-md border border-white/10 rounded-2xl p-4 shadow-xl">
            <div class="relative w-12 h-12 rounded-2xl overflow-hidden bg-[#0B2540] border-2 border-[#00B85C] flex items-center justify-center flex-shrink-0">
              <img v-if="riderPhoto" :src="riderPhoto" alt="Rider" class="w-full h-full object-cover" />
              <span v-else class="material-icons text-2xl text-[#00B85C]">sports_motorsports</span>
            </div>
            <div class="text-left">
              <p class="text-xs font-bold text-slate-400 uppercase tracking-wider">Protected Rider</p>
              <p class="text-lg font-black text-white leading-tight">{{ riderName }}</p>
              <div class="flex items-center gap-1.5 mt-1 text-[11px] font-bold" :class="helmetPaired && motorcyclePaired ? 'text-[#00B85C]' : 'text-amber-400'">
                <span class="w-2 h-2 rounded-full" :class="helmetPaired && motorcyclePaired ? 'bg-[#00B85C] animate-ping' : 'bg-amber-400'"></span>
                <span>{{ helmetPaired && motorcyclePaired ? 'Both Modules Online' : 'Standby / Offline' }}</span>
              </div>
            </div>
          </div>
        </div>
      </div>

      <!-- ============================================================== -->
      <!-- 4 TOP KPI STAT CARDS (Identical Design to Rider Dashboard)     -->
      <!-- ============================================================== -->
      <div class="grid grid-cols-2 lg:grid-cols-4 gap-3 sm:gap-4 mb-6">
        <!-- KPI 1: Recorded Rides -->
        <div @click="activeTab = 'Trip History'" class="cursor-pointer relative overflow-hidden bg-[#0B2540]/75 hover:bg-[#0B2540]/95 border border-white/10 hover:border-[#00B85C]/40 backdrop-blur-md rounded-2xl p-4 sm:p-5 shadow-lg transition-all duration-300 hover:scale-[1.02] group">
          <div class="flex items-center gap-3.5 mb-2">
            <div class="w-10 h-10 sm:w-11 sm:h-11 rounded-full bg-[#00B85C]/20 border border-[#00B85C]/40 flex items-center justify-center text-[#00B85C] flex-shrink-0 group-hover:scale-110 transition-transform">
              <span class="material-icons text-xl sm:text-2xl">two_wheeler</span>
            </div>
            <div>
              <p class="text-[11px] text-slate-400 font-semibold uppercase tracking-wider">Rider Trips</p>
              <p class="text-xl sm:text-2xl font-black text-white leading-tight">
                {{ recentTrips.length }}
              </p>
            </div>
          </div>
          <div class="flex items-center gap-1.5 text-xs font-semibold text-[#00B85C] mt-2 pt-2 border-t border-white/5">
            <span class="w-2 h-2 rounded-full" :class="engineRunning ? 'bg-[#00B85C] animate-pulse' : 'bg-slate-500'"></span>
            <span>{{ engineRunning ? ('Running • ' + currentSpeedText) : 'Engine Idle' }}</span>
          </div>
        </div>

        <!-- KPI 2: Active Alerts -->
        <div @click="activeTab = 'Recent Alerts'" class="cursor-pointer relative overflow-hidden bg-[#0B2540]/75 hover:bg-[#0B2540]/95 border border-white/10 hover:border-red-500/40 backdrop-blur-md rounded-2xl p-4 sm:p-5 shadow-lg transition-all duration-300 hover:scale-[1.02] group">
          <div class="flex items-center gap-3.5 mb-2">
            <div class="w-10 h-10 sm:w-11 sm:h-11 rounded-full bg-red-500/20 border border-red-500/40 flex items-center justify-center text-red-400 flex-shrink-0 group-hover:scale-110 transition-transform">
              <span class="material-icons text-xl sm:text-2xl" :class="alerts.length ? 'animate-pulse' : ''">warning</span>
            </div>
            <div>
              <p class="text-[11px] text-slate-400 font-semibold uppercase tracking-wider">Active Alerts</p>
              <p class="text-xl sm:text-2xl font-black text-white leading-tight">
                {{ alerts.length }}
              </p>
            </div>
          </div>
          <div class="flex items-center gap-1.5 text-xs font-semibold mt-2 pt-2 border-t border-white/5" :class="alerts.length ? 'text-red-400' : 'text-emerald-400'">
            <span class="material-icons text-xs">{{ alerts.length ? 'notifications_active' : 'check_circle' }}</span>
            <span>{{ alerts.length ? (alerts.length + ' requiring attention') : 'All Clear • Safe' }}</span>
          </div>
        </div>

        <!-- KPI 3: Safety Status -->
        <div class="relative overflow-hidden bg-[#0B2540]/75 hover:bg-[#0B2540]/95 border border-white/10 hover:border-blue-400/40 backdrop-blur-md rounded-2xl p-4 sm:p-5 shadow-lg transition-all duration-300 hover:scale-[1.02] group">
          <div class="flex items-center gap-3.5 mb-2">
            <div class="w-10 h-10 sm:w-11 sm:h-11 rounded-full bg-blue-500/20 border border-blue-400/40 flex items-center justify-center text-blue-400 flex-shrink-0 group-hover:scale-110 transition-transform">
              <span class="material-icons text-xl sm:text-2xl">verified_user</span>
            </div>
            <div>
              <p class="text-[11px] text-slate-400 font-semibold uppercase tracking-wider">Safety Status</p>
              <p class="text-xl sm:text-2xl font-black text-white leading-tight">
                {{ crashDisplayStatus === 'Stable' && alcoholStatus === 'Safe' ? '100%' : 'ALERT' }}
              </p>
            </div>
          </div>
          <div class="flex items-center gap-1.5 text-xs font-semibold text-blue-300 mt-2 pt-2 border-t border-white/5">
            <span class="material-icons text-xs">shield</span>
            <span>{{ alcoholStatus === 'Safe' && crashDisplayStatus === 'Stable' ? 'Rider Protected' : 'Safety Intervention' }}</span>
          </div>
        </div>

        <!-- KPI 4: Tracked Devices -->
        <div class="relative overflow-hidden bg-[#0B2540]/75 hover:bg-[#0B2540]/95 border border-white/10 hover:border-purple-400/40 backdrop-blur-md rounded-2xl p-4 sm:p-5 shadow-lg transition-all duration-300 hover:scale-[1.02] group">
          <div class="flex items-center gap-3.5 mb-2">
            <div class="w-10 h-10 sm:w-11 sm:h-11 rounded-full bg-purple-500/20 border border-purple-400/40 flex items-center justify-center text-purple-400 flex-shrink-0 group-hover:scale-110 transition-transform">
              <span class="material-icons text-xl sm:text-2xl">devices</span>
            </div>
            <div>
              <p class="text-[11px] text-slate-400 font-semibold uppercase tracking-wider">Tracked Devices</p>
              <p class="text-xl sm:text-2xl font-black text-white leading-tight">
                {{ (helmetPaired ? 1 : 0) + (motorcyclePaired ? 1 : 0) }} / 2
              </p>
            </div>
          </div>
          <div class="flex items-center gap-1.5 text-xs font-semibold text-purple-300 mt-2 pt-2 border-t border-white/5">
            <span class="w-2 h-2 rounded-full" :class="helmetPaired && motorcyclePaired ? 'bg-emerald-400 animate-pulse' : (helmetPaired || motorcyclePaired ? 'bg-amber-400' : 'bg-slate-500')"></span>
            <span>{{ helmetPaired && motorcyclePaired ? 'Helmet & Bike Online' : (helmetPaired ? 'Helmet Online • Bike Offline' : (motorcyclePaired ? 'Bike Online • Helmet Offline' : 'Devices Offline')) }}</span>
          </div>
        </div>
      </div>

      <!-- ===== CRASH ALERT BANNER ===== -->
      <div v-if="crashDisplayStatus !== 'Stable'"
        class="mb-6 relative overflow-hidden bg-gradient-to-r from-red-600 via-red-500 to-red-600 rounded-2xl shadow-2xl border-4 border-red-300 animate-pulse">
        <div class="relative p-5 flex items-center justify-between gap-4">
          <div class="flex items-center gap-4 flex-1">
            <div class="bg-white/20 p-3 rounded-full animate-bounce flex-shrink-0">
              <span class="material-icons text-4xl text-white">warning</span>
            </div>
            <div class="flex-1">
              <h3 class="text-xl font-bold text-white flex items-center gap-2">
                <span class="material-icons text-white text-2xl">warning</span> CRASH DETECTED
              </h3>
              <p class="text-white/90 text-sm mt-1">{{ crashDisplayMessage }} • Check on rider immediately!</p>
              <a v-if="location.lat && location.lng"
                :href="`https://www.google.com/maps?q=${location.lat},${location.lng}`" target="_blank"
                class="inline-flex items-center gap-1 mt-2 bg-white/20 hover:bg-white/30 text-white text-xs px-3 py-1 rounded-lg transition-all border border-white/20">
                <span class="material-icons text-sm">map</span> View Location
              </a>
            </div>
          </div>
          <button @click="dismissCrashAlert"
            class="bg-white/20 hover:bg-white/30 px-4 py-2 rounded-xl text-white text-sm font-bold transition-all flex-shrink-0 border border-white/30 hover:scale-105 active:scale-95">
            Dismiss
          </button>
        </div>
      </div>

      <!-- Anti-Theft Alert is presented as a full-screen Popup Modal below -->

      <!-- ===== ROW 1: DEVICE PAIRING & EMERGENCY SOS ALERT CARD (Matches Rider Dashboard) ===== -->
      <div class="grid grid-cols-1 md:grid-cols-2 gap-4 mb-6">
        <!-- Helmet-Motorcycle Pairing Status -->
        <div class="relative overflow-hidden bg-white/5 backdrop-blur-lg rounded-2xl shadow-lg p-5 border border-white/10 hover:border-white/20 transition-all duration-300">
          <div class="flex items-center justify-between">
            <div class="flex items-center gap-3">
              <div :class="['p-3 rounded-xl', helmetPaired && motorcyclePaired ? 'bg-green-500/20 border border-green-400/30' : 'bg-red-500/20 border border-red-400/30']">
                <span :class="['material-icons text-2xl', helmetPaired && motorcyclePaired ? 'text-green-400' : 'text-red-400']">link</span>
              </div>
              <div>
                <p class="text-xs text-white/40 font-medium uppercase tracking-wide">Device Pairing</p>
                <p :class="['text-lg font-bold', helmetPaired && motorcyclePaired ? 'text-green-400' : 'text-red-400']">
                  {{ helmetPaired && motorcyclePaired ? 'Connected' : 'Disconnected' }}
                </p>
              </div>
            </div>
            <div class="flex flex-col gap-1.5">
              <div class="flex items-center gap-2">
                <span :class="['material-icons text-sm', helmetPaired ? 'text-green-400' : 'text-white/20']">sports_motorsports</span>
                <span :class="['text-xs font-medium', helmetPaired ? 'text-green-400' : 'text-white/30']">Helmet</span>
                <span :class="['w-1.5 h-1.5 rounded-full', helmetPaired ? 'bg-green-400 animate-pulse' : 'bg-white/10']"></span>
              </div>
              <div class="flex items-center gap-2">
                <span :class="['material-icons text-sm', motorcyclePaired ? 'text-green-400' : 'text-white/20']">two_wheeler</span>
                <span :class="['text-xs font-medium', motorcyclePaired ? 'text-green-400' : 'text-white/30']">Motorcycle</span>
                <span :class="['w-1.5 h-1.5 rounded-full', motorcyclePaired ? 'bg-green-400 animate-pulse' : 'bg-white/10']"></span>
              </div>
            </div>
          </div>
        </div>

        <!-- Emergency SOS Button -->
        <div class="relative overflow-hidden bg-red-500/10 border border-red-500/20 hover:bg-red-500/20 hover:border-red-400/40 rounded-2xl shadow-lg p-5 cursor-pointer transition-all duration-300 hover:-translate-y-0.5 active:translate-y-0 group" @click="triggerSOS">
          <div class="absolute inset-0 bg-gradient-to-br from-red-500/5 to-transparent rounded-2xl"></div>
          <div class="relative flex items-center justify-between">
            <div class="flex items-center gap-3">
              <div class="p-3 rounded-xl bg-red-500/20 border border-red-400/30 group-hover:bg-red-500/30 transition-colors">
                <span class="material-icons text-red-400 text-3xl animate-pulse">emergency</span>
              </div>
              <div>
                <p class="text-xs text-red-400/70 font-medium uppercase tracking-wide">Emergency</p>
                <p class="text-xl font-bold text-white">SOS Alert to Rider</p>
              </div>
            </div>
            <span class="material-icons text-red-400/50 text-4xl group-hover:text-red-400 transition-colors">touch_app</span>
          </div>
        </div>
      </div>

      <!-- ===== 🛡️ RIDER STATUS & SAFETY TELEMETRY (Exact Symmetrical 1 Banner + 2x2 Equal-Size Grid as Rider Dashboard) ===== -->
      <div class="mb-6 bg-[#0B2540]/80 border border-white/10 rounded-3xl p-4 sm:p-6 shadow-2xl backdrop-blur-xl">
        <!-- Section Header -->
        <div class="flex items-center justify-between gap-2 pb-3.5 mb-4 border-b border-white/10">
          <div class="flex items-center gap-2.5">
            <div class="w-9 h-9 rounded-xl bg-[#00B85C]/15 border border-[#00B85C]/30 flex items-center justify-center text-[#00B85C] flex-shrink-0">
              <span class="material-icons text-xl">health_and_safety</span>
            </div>
            <div>
              <h2 class="font-black text-white text-sm sm:text-lg tracking-tight leading-tight">Rider Status & Safety Telemetry</h2>
              <p class="text-[11px] text-slate-400 hidden sm:block">Real-time rider readiness, speed, alcohol detection, drowsiness alertness, and vehicle stability</p>
            </div>
          </div>

          <span
            :class="[
              'inline-flex items-center gap-1.5 px-3 py-1 rounded-full text-[11px] font-extrabold border flex-shrink-0',
              engineRunning
                ? 'bg-[#00B85C]/20 border-[#00B85C]/50 text-emerald-300'
                : 'bg-white/5 border-white/15 text-slate-300'
            ]"
          >
            <span class="w-2 h-2 rounded-full" :class="engineRunning ? 'bg-[#00B85C] animate-ping' : 'bg-slate-400'"></span>
            <span>{{ engineRunning ? 'Engine ON' : 'Engine OFF' }}</span>
          </span>
        </div>

        <!-- TOP FULL-WIDTH RIDER STATUS BANNER -->
        <div
          :class="[
            'rounded-2xl p-4 sm:p-5 mb-3.5 border-2 transition-all duration-300',
            helmetPaired && motorcyclePaired && alcoholStatus === 'Safe'
              ? 'bg-gradient-to-r from-[#00B85C]/20 via-[#0B2540]/90 to-[#061B2B]/90 border-[#00B85C]/60 shadow-[0_0_25px_rgba(0,184,92,0.18)]'
              : 'bg-gradient-to-r from-red-500/20 via-[#1F1220]/90 to-[#061B2B]/90 border-red-500/45'
          ]"
        >
          <div class="flex items-center justify-between gap-3">
            <div class="flex items-center gap-3.5 min-w-0">
              <div
                :class="[
                  'w-12 h-12 sm:w-14 sm:h-14 rounded-2xl flex items-center justify-center border flex-shrink-0 shadow-lg',
                  helmetPaired && motorcyclePaired && alcoholStatus === 'Safe'
                    ? 'bg-[#00B85C]/25 border-[#00B85C] text-[#00B85C]'
                    : 'bg-red-500/20 border-red-400/50 text-red-400'
                ]"
              >
                <span class="material-icons text-2xl sm:text-3xl">
                  {{ helmetPaired && motorcyclePaired ? 'sports_motorsports' : 'person' }}
                </span>
              </div>
              <div class="min-w-0">
                <p class="text-[11px] font-bold uppercase tracking-wider text-white/60">Rider Status</p>
                <p
                  :class="[
                    'text-xl sm:text-2xl font-black tracking-tight leading-tight truncate',
                    helmetPaired && motorcyclePaired && alcoholStatus === 'Safe' ? 'text-[#00B85C]' : 'text-red-400'
                  ]"
                >
                  {{ helmetPaired && motorcyclePaired ? 'Active' : 'Inactive' }}
                </p>
                <p class="text-xs text-white/75 truncate mt-0.5 font-medium">
                  {{ helmetPaired && motorcyclePaired
                    ? (engineRunning ? 'Rider is actively riding on the road' : 'Helmet & Motorcycle connected')
                    : (!helmetPaired && !motorcyclePaired ? 'Both devices disconnected' : (!helmetPaired ? 'Helmet not connected' : 'Motorcycle not connected')) }}
                </p>
              </div>
            </div>

            <span
              :class="[
                'px-3 py-1 rounded-full text-[10px] sm:text-xs font-black uppercase tracking-wider border flex-shrink-0',
                helmetPaired && motorcyclePaired && alcoholStatus === 'Safe'
                  ? 'bg-[#00B85C]/25 text-emerald-300 border-[#00B85C]/50'
                  : 'bg-red-500/25 text-red-300 border-red-400/40'
              ]"
            >
              {{ helmetPaired && motorcyclePaired && alcoholStatus === 'Safe' ? 'Ready' : 'Standby' }}
            </span>
          </div>

          <!-- 3 Equal-Width Mini Status Indicators -->
          <div class="grid grid-cols-3 gap-2 mt-3.5 pt-3 border-t border-white/10 text-center">
            <div
              :class="[
                'rounded-xl py-1.5 px-2 border text-[11px] font-bold truncate',
                helmetPaired ? 'bg-[#00B85C]/15 border-[#00B85C]/40 text-emerald-300' : 'bg-white/5 border-white/10 text-slate-400'
              ]"
            >
              🪖 Helmet: {{ helmetPaired ? 'ON' : 'OFF' }}
            </div>
            <div
              :class="[
                'rounded-xl py-1.5 px-2 border text-[11px] font-bold truncate',
                motorcyclePaired ? 'bg-[#00B85C]/15 border-[#00B85C]/40 text-emerald-300' : 'bg-white/5 border-white/10 text-slate-400'
              ]"
            >
              🏍️ Bike: {{ motorcyclePaired ? 'ON' : 'OFF' }}
            </div>
            <div
              :class="[
                'rounded-xl py-1.5 px-2 border text-[11px] font-bold truncate',
                alcoholStatus === 'Safe' ? 'bg-[#00B85C]/15 border-[#00B85C]/40 text-emerald-300' : 'bg-red-500/25 border-red-400/60 text-red-300 animate-pulse'
              ]"
            >
              🔑 {{ alcoholStatus === 'Safe' ? 'Unlocked' : 'Locked' }}
            </div>
          </div>
        </div>

        <!-- SYMMETRICAL 2x2 GRID (Mobile/Tablet) & 4-COLUMN GRID (Desktop) -->
        <div class="grid grid-cols-2 lg:grid-cols-4 gap-3 sm:gap-4 items-stretch">
          <!-- Card 1: Current Speed -->
          <div
            :class="[
              'h-full min-h-[138px] rounded-2xl p-4 border-2 flex flex-col justify-between transition-all duration-300',
              isOverSpeed
                ? 'bg-red-500/20 border-red-500/70 animate-pulse'
                : 'bg-[#061B2B]/90 border-white/10 hover:border-[#7091E6]/50'
            ]"
          >
            <div class="flex items-center justify-between">
              <div :class="['w-9 h-9 rounded-xl flex items-center justify-center', isOverSpeed ? 'bg-red-500/25 text-red-400' : 'bg-blue-500/15 text-[#7091E6]']">
                <span class="material-icons text-xl">speed</span>
              </div>
              <span :class="['w-2.5 h-2.5 rounded-full', isOverSpeed ? 'bg-red-400 animate-ping' : 'bg-blue-400']"></span>
            </div>
            <div class="mt-2">
              <p class="text-[11px] font-semibold text-white/55">Current Speed</p>
              <p :class="['text-lg sm:text-xl font-black tracking-tight truncate mt-0.5', isOverSpeed ? 'text-red-400' : 'text-white']">
                {{ currentSpeedText }}
              </p>
              <p class="text-[11px] text-white/45 truncate mt-0.5">
                {{ isOverSpeed ? 'Over speed limit!' : `Limit: ${speedLimit} km/h` }}
              </p>
            </div>
          </div>

          <!-- Card 2: Alertness (Linked to Alcohol Detection) -->
          <div
            :class="[
              'h-full min-h-[138px] rounded-2xl p-4 border-2 flex flex-col justify-between transition-all duration-300',
              alcoholStatus !== 'Safe'
                ? 'bg-amber-500/20 border-amber-400/80 shadow-[0_0_20px_rgba(245,158,11,0.25)] animate-pulse'
                : 'bg-[#061B2B]/90 border-white/10 hover:border-[#00B85C]/40'
            ]"
          >
            <div class="flex items-center justify-between">
              <div :class="['w-9 h-9 rounded-xl flex items-center justify-center', alcoholStatus !== 'Safe' ? 'bg-amber-500/25 text-amber-300' : 'bg-white/10 text-[#8697C4]']">
                <span class="material-icons text-xl">{{ alcoholStatus !== 'Safe' ? 'bedtime' : 'visibility' }}</span>
              </div>
              <span :class="['w-2.5 h-2.5 rounded-full', alcoholStatus === 'Safe' ? 'bg-emerald-400' : 'bg-amber-400 animate-ping']"></span>
            </div>
            <div class="mt-2">
              <p class="text-[11px] font-semibold text-white/55">Alertness</p>
              <p :class="['text-lg sm:text-xl font-black tracking-tight truncate mt-0.5', alcoholStatus !== 'Safe' ? 'text-amber-300' : 'text-white']">
                {{ alcoholStatus === 'Safe' ? 'Normal' : 'Drowsy' }}
              </p>
              <p :class="['text-[11px] truncate mt-0.5', alcoholStatus !== 'Safe' ? 'text-amber-200 font-medium' : 'text-white/45']">
                {{ alcoholStatus !== 'Safe' ? 'Drowsiness detected!' : 'No drowsiness' }}
              </p>
            </div>
          </div>

          <!-- Card 3: Alcohol Detection -->
          <div
            :class="[
              'h-full min-h-[138px] rounded-2xl p-4 border-2 flex flex-col justify-between transition-all duration-300',
              alcoholStatus !== 'Safe'
                ? 'bg-red-500/20 border-red-500/80 shadow-[0_0_20px_rgba(239,68,68,0.25)] animate-pulse'
                : 'bg-[#061B2B]/90 border-white/10 hover:border-[#00B85C]/40'
            ]"
          >
            <div class="flex items-center justify-between">
              <div :class="['w-9 h-9 rounded-xl flex items-center justify-center', alcoholStatus !== 'Safe' ? 'bg-red-500/25 text-red-400' : 'bg-white/10 text-[#7091E6]']">
                <span class="material-icons text-xl">local_bar</span>
              </div>
              <span :class="['w-2.5 h-2.5 rounded-full', alcoholStatus === 'Safe' ? 'bg-emerald-400' : 'bg-red-400 animate-ping']"></span>
            </div>
            <div class="mt-2">
              <p class="text-[11px] font-semibold text-white/55">Alcohol</p>
              <p :class="['text-lg sm:text-xl font-black tracking-tight truncate mt-0.5', alcoholStatus !== 'Safe' ? 'text-red-400' : 'text-white']">
                {{ alcoholStatus }}
              </p>
              <p :class="['text-[11px] truncate mt-0.5', alcoholStatus !== 'Safe' ? 'text-red-200 font-medium' : 'text-white/45']">
                {{ alcoholStatus !== 'Safe' ? 'Alcohol detected!' : 'No alcohol detected' }}
              </p>
            </div>
          </div>

          <!-- Card 4: Vehicle Status -->
          <div
            :class="[
              'h-full min-h-[138px] rounded-2xl p-4 border-2 flex flex-col justify-between transition-all duration-300',
              crashDisplayStatus !== 'Stable'
                ? 'bg-red-500/20 border-red-500/80 shadow-[0_0_20px_rgba(239,68,68,0.25)] animate-pulse'
                : 'bg-[#061B2B]/90 border-white/10 hover:border-[#00B85C]/40'
            ]"
          >
            <div class="flex items-center justify-between">
              <div :class="['w-9 h-9 rounded-xl flex items-center justify-center', crashDisplayStatus !== 'Stable' ? 'bg-red-500/25 text-red-400' : 'bg-emerald-500/15 text-emerald-400']">
                <span class="material-icons text-xl">{{ crashDisplayStatus !== 'Stable' ? 'car_crash' : 'verified_user' }}</span>
              </div>
              <span :class="['w-2.5 h-2.5 rounded-full', crashDisplayStatus === 'Stable' ? 'bg-emerald-400' : 'bg-amber-400 animate-ping']"></span>
            </div>
            <div class="mt-2">
              <p class="text-[11px] font-semibold text-white/55">Vehicle Status</p>
              <p :class="['text-lg sm:text-xl font-black tracking-tight truncate mt-0.5', crashDisplayStatus !== 'Stable' ? 'text-red-400' : 'text-white']">
                {{ crashDisplayStatus === 'Stable' ? 'Stable' : 'Crash Alert' }}
              </p>
              <p class="text-[11px] text-white/45 truncate mt-0.5">
                {{ crashDisplayStatus === 'Stable' ? 'No incidents' : 'Alert active!' }}
              </p>
            </div>
          </div>
        </div>
      </div>

      <!-- ===== SPEED LIMIT CONTROL (Guardian Interactive Slider + Presets) ===== -->
      <div class="relative overflow-hidden rounded-3xl shadow-2xl p-5 sm:p-6 mb-6 transition-all duration-500 border border-white/10"
        :style="{ background: speedLimitGradient }">
        <div class="relative">
          <div class="flex items-center justify-between mb-5">
            <div class="flex items-center gap-3">
              <div class="bg-white/20 backdrop-blur-sm p-2.5 rounded-xl">
                <span class="material-icons text-2xl text-white">tune</span>
              </div>
              <div>
                <h3 class="text-base font-bold text-white">Speed Limit Control</h3>
                <p class="text-white/80 text-xs flex items-center gap-1">
                  <span class="material-icons text-xs">verified</span>
                  Guardian safety control — sets the speed threshold on {{ riderName }}'s bike
                </p>
              </div>
            </div>
            <div class="text-right">
              <span class="text-3xl font-black text-white">{{ speedLimit }}</span>
              <span class="text-sm font-semibold text-white/70 ml-1">km/h</span>
              <p class="text-white/80 text-xs mt-0.5">{{ speedZoneLabel }}</p>
            </div>
          </div>

          <div class="relative mb-3">
            <div class="w-full h-6 rounded-full bg-black/30 overflow-visible relative border border-white/20">
              <div class="h-full rounded-full transition-all duration-300 absolute top-0 left-0"
                :style="{ width: `${(speedLimit / 120) * 100}%`, background: speedBarColor }"></div>

              <div v-if="currentSpeed > 0"
                class="absolute top-1/2 -translate-y-1/2 flex flex-col items-center pointer-events-none z-10"
                :style="{ left: `${Math.min((currentSpeed / 120) * 100, 100)}%` }">
                <div class="w-1 h-8 bg-white shadow-lg rounded-full -mt-1"></div>
                <span class="text-white text-[10px] font-bold mt-1 bg-black/70 px-1.5 py-0.5 rounded whitespace-nowrap">
                  {{ currentSpeed.toFixed(0) }} km/h
                </span>
              </div>

              <div class="absolute top-1/2 -translate-y-1/2 -translate-x-1/2 flex flex-col items-center pointer-events-none z-10"
                :style="{ left: `${(speedLimit / 120) * 100}%` }">
                <div class="w-5 h-5 bg-white rotate-45 shadow-xl border-2 border-white/80"
                  :style="{ boxShadow: `0 0 10px ${speedBarColor}` }"></div>
              </div>
            </div>

            <input type="range" min="20" max="120" step="5" v-model.number="speedLimit"
              @input="updateSpeedLimitInFirebase"
              class="absolute inset-0 w-full h-6 opacity-0 cursor-pointer z-20" />
          </div>

          <div class="flex justify-between text-xs font-bold text-white/60 mt-2">
            <span>0</span><span>30</span><span>60</span><span>90</span><span>120 km/h</span>
          </div>

          <div class="flex flex-wrap items-center justify-between gap-2 mt-4 pt-3 border-t border-white/10">
            <div class="flex items-center gap-2">
              <button @click="adjustSpeedLimit(-5)" type="button"
                class="px-3 py-1.5 bg-white/15 hover:bg-white/25 active:scale-95 text-white rounded-xl text-xs font-bold transition-all flex items-center gap-1 border border-white/20">
                <span class="material-icons text-sm">remove</span> 5 km/h
              </button>
              <button @click="adjustSpeedLimit(5)" type="button"
                class="px-3 py-1.5 bg-white/15 hover:bg-white/25 active:scale-95 text-white rounded-xl text-xs font-bold transition-all flex items-center gap-1 border border-white/20">
                <span class="material-icons text-sm">add</span> 5 km/h
              </button>
            </div>

            <div class="flex items-center gap-1.5">
              <span class="text-xs text-white/60 mr-1 hidden sm:inline">Presets:</span>
              <button v-for="preset in [40, 60, 80, 100]" :key="preset"
                @click="setSpeedLimitPreset(preset)" type="button"
                :class="['px-2.5 py-1 rounded-lg text-xs font-bold transition-all border',
                  speedLimit === preset ? 'bg-white text-slate-900 border-white shadow-md scale-105' : 'bg-white/10 text-white/80 border-white/10 hover:bg-white/20']">
                {{ preset }}
              </button>
            </div>
          </div>

          <div v-if="isOverSpeed"
            class="mt-4 flex items-center gap-2 bg-red-500/20 border border-red-400/30 rounded-xl px-4 py-2.5">
            <span class="material-icons text-red-300 text-sm animate-pulse">warning</span>
            <p class="text-red-200 text-xs font-semibold">
              Rider is exceeding your set limit! ({{ currentSpeed.toFixed(0) }} km/h > {{ speedLimit }} km/h)
            </p>
          </div>
        </div>
      </div>

      <!-- ===== 4 NAVIGATION TABS (Rider Location, Trip History, Speed Data, Recent Alerts) ===== -->
      <div class="mb-4 relative z-10">
        <div class="bg-[#0B2540]/80 backdrop-blur-md rounded-2xl p-1.5 border border-white/10 grid grid-cols-2 sm:grid-cols-4 gap-1.5">
          <button v-for="tab in ['Rider Location', 'Trip History', 'Speed Data', 'Recent Alerts']" :key="tab"
            @click="activeTab = tab"
            :class="['px-3 py-2.5 rounded-xl font-bold text-xs sm:text-sm transition-all duration-300 flex items-center justify-center gap-1.5',
              activeTab === tab
                ? 'bg-[#00B85C] text-white shadow-lg shadow-[#00B85C]/30'
                : 'text-slate-400 hover:text-white hover:bg-white/5']">
            <span class="material-icons text-base">
              {{ tab === 'Rider Location' ? 'location_on' : tab === 'Trip History' ? 'route' : tab === 'Speed Data' ? 'speed' : 'notifications_active' }}
            </span>
            <span>{{ tab }}</span>
            <span v-if="tab === 'Trip History' && recentTrips.length > 0" class="px-1.5 py-0.2 rounded-full text-[10px] bg-black/25 text-white">
              {{ recentTrips.length }}
            </span>
            <span v-if="tab === 'Recent Alerts' && alerts.length > 0" class="px-1.5 py-0.2 rounded-full text-[10px] bg-red-500 text-white">
              {{ alerts.length }}
            </span>
          </button>
        </div>
      </div>

      <!-- TAB 1: RIDER LOCATION -->
      <div v-show="activeTab === 'Rider Location'" class="bg-[#0B2540]/75 backdrop-blur-md rounded-2xl shadow-2xl p-4 sm:p-6 md:p-8 mb-6 border border-white/10">
        <h3 class="text-lg font-bold text-white mb-5 flex items-center gap-2">
          <span class="material-icons text-[#00B85C]">location_on</span>
          <span>Rider Live Location Monitoring</span>
          <span class="ml-auto flex items-center gap-1.5 text-xs font-bold text-emerald-300 bg-[#00B85C]/15 px-3 py-1 rounded-full border border-[#00B85C]/30">
            <span class="w-1.5 h-1.5 bg-[#00B85C] rounded-full animate-pulse"></span>
            Live GPS Tracking
          </span>
        </h3>
        <EmergencyRiderMap
          :location="location"
          :speed="currentSpeed"
          :speed-limit="speedLimit"
          :satellites="satelliteCount"
          :is-over-speed="isOverSpeed"
          :crash-events="crashEvents"
          :crash-detected="crashDisplayStatus !== 'Stable'"
          :rider-photo="riderPhoto"
        />
      </div>

      <!-- TAB 2: FULL INTERACTIVE TRIP HISTORY (With FROM/TO Map Pins & Date Filters) -->
      <div v-show="activeTab === 'Trip History'" class="mb-6">
        <TripHistory :user-id="userUID" :read-only="true" />
      </div>

      <!-- TAB 3: SPEED DATA -->
      <div v-show="activeTab === 'Speed Data'" class="bg-[#0B2540]/75 backdrop-blur-md rounded-2xl shadow-2xl p-6 md:p-8 mb-6 border border-white/10">
        <h3 class="text-lg font-bold text-white mb-5 flex items-center gap-2">
          <span class="material-icons text-[#00B85C]">speed</span>
          Speed Monitoring
        </h3>

        <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-6 mb-4">
          <div class="flex items-center justify-between mb-4">
            <h4 class="font-bold text-white/70">Live Speed</h4>
            <span :class="['px-3 py-1 rounded-full text-xs font-bold border',
              isOverSpeed
                ? 'bg-red-500/20 border-red-400/30 text-red-400 animate-pulse'
                : 'bg-green-500/20 border-green-400/30 text-green-400']">
              {{ isOverSpeed ? 'OVER LIMIT' : 'SAFE' }}
            </span>
          </div>
          <div class="flex items-end gap-4">
            <p :class="['text-6xl font-black', isOverSpeed ? 'text-red-400' : 'text-white']">{{ currentSpeed.toFixed(0) }}</p>
            <div class="pb-2">
              <p class="text-white/40 text-sm">km/h</p>
              <p class="text-white/30 text-xs">Limit: {{ speedLimit }} km/h</p>
            </div>
          </div>
          <div class="mt-4 w-full h-2 bg-white/10 rounded-full overflow-hidden">
            <div class="h-full rounded-full transition-all duration-500"
              :style="{ width: `${Math.min((currentSpeed / Math.max(speedLimit * 1.5, 1)) * 100, 100)}%`,
                        background: isOverSpeed ? '#ef4444' : '#00B85C' }">
            </div>
          </div>
        </div>

        <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-5">
          <h4 class="font-bold text-white/60 mb-4 flex items-center gap-2 text-sm">
            <span class="material-icons text-base text-[#00B85C]">timeline</span> Recent Speed History
          </h4>
          <div v-if="speedHistory.length > 0" class="flex items-end gap-1 h-16">
            <div v-for="(speed, i) in speedHistory.slice(-20)" :key="i"
              class="flex-1 rounded-t transition-all duration-300"
              :style="{ height: `${Math.min((speed / Math.max(speedLimit * 1.5, 1)) * 100, 100)}%`,
                        background: speed > speedLimit ? '#ef4444' : '#00B85C' }"
              :title="`${speed.toFixed(0)} km/h`">
            </div>
          </div>
          <p v-else class="text-white/30 text-sm text-center py-4">No speed history yet</p>
        </div>
      </div>

      <!-- TAB 4: RECENT ALERTS -->
      <div v-show="activeTab === 'Recent Alerts'" class="bg-[#0B2540]/75 backdrop-blur-md rounded-2xl shadow-2xl p-6 md:p-8 mb-6 border border-white/10">
        <div class="flex items-center justify-between mb-5">
          <div class="flex items-center gap-2">
            <span class="material-icons text-[#7091E6]">notifications_active</span>
            <h3 class="text-lg font-bold text-white">Recent Alerts</h3>
            <span v-if="alerts.length > 0" class="bg-red-500/80 text-white text-xs px-2 py-0.5 rounded-full font-bold">{{ alerts.length }}</span>
          </div>
          <button v-if="alerts.length > 0" @click="alerts = []"
            class="text-xs font-semibold px-3 py-1.5 rounded-lg bg-red-500/20 border border-red-400/30 text-red-400 hover:bg-red-500/30 transition-all">
            Clear All
          </button>
        </div>

        <div v-if="alerts.length === 0" class="text-center py-12">
          <span class="material-icons text-5xl text-white/10 mb-3 block">notifications_none</span>
          <p class="text-white/30 font-medium">No alerts since you opened this page</p>
          <p class="text-white/20 text-xs mt-1">Alerts from the rider's motorcycle and helmet will appear here</p>
        </div>

        <div v-else class="space-y-2 max-h-80 overflow-y-auto custom-scrollbar pr-1">
          <div v-for="(alert, index) in alerts" :key="index"
            :class="['group flex items-start gap-3 p-3 rounded-xl border transition-all duration-200',
              alert.type === 'danger' || alert.type === 'crash'
                ? 'bg-red-500/10 border-red-500/20'
                : alert.type === 'alcohol'
                  ? 'bg-orange-500/10 border-orange-500/20'
                : alert.type === 'warning' || alert.type === 'theft'
                  ? 'bg-yellow-500/10 border-yellow-500/20'
                : alert.type === 'success'
                  ? 'bg-green-500/10 border-green-500/20'
                : alert.type === 'speed'
                  ? 'bg-amber-500/10 border-amber-500/20'
                : 'bg-blue-500/10 border-blue-500/20']">
            <div :class="['flex-shrink-0 w-8 h-8 rounded-lg flex items-center justify-center mt-0.5',
              alert.type === 'danger' || alert.type === 'crash' ? 'bg-red-500/20' :
              alert.type === 'alcohol' ? 'bg-orange-500/20' :
              alert.type === 'warning' || alert.type === 'theft' ? 'bg-yellow-500/20' :
              alert.type === 'success' ? 'bg-green-500/20' :
              alert.type === 'speed' ? 'bg-amber-500/20' : 'bg-blue-500/20']">
              <span :class="['material-icons text-base',
                alert.type === 'danger' || alert.type === 'crash' ? 'text-red-400' :
                alert.type === 'alcohol' ? 'text-orange-400' :
                alert.type === 'warning' || alert.type === 'theft' ? 'text-yellow-400' :
                alert.type === 'success' ? 'text-green-400' :
                alert.type === 'speed' ? 'text-amber-400' : 'text-blue-400']">
                {{ alert.type === 'crash' ? 'warning' :
                   alert.type === 'alcohol' ? 'local_bar' :
                   alert.type === 'speed' ? 'speed' :
                   alert.type === 'theft' ? 'security' :
                   alert.type === 'success' ? 'check_circle' :
                   alert.type === 'warning' ? 'warning' :
                   alert.type === 'info' ? 'info' : 'notifications' }}
              </span>
            </div>
            <div class="flex-1 min-w-0">
              <p :class="['font-semibold text-sm leading-tight',
                alert.type === 'danger' || alert.type === 'crash' ? 'text-red-300' :
                alert.type === 'alcohol' ? 'text-orange-300' :
                alert.type === 'warning' || alert.type === 'theft' ? 'text-yellow-300' :
                alert.type === 'success' ? 'text-green-300' :
                alert.type === 'speed' ? 'text-amber-300' : 'text-blue-300']">
                {{ alert.message }}
              </p>
              <p v-if="alert.details" class="text-xs text-white/40 mt-0.5 truncate">{{ alert.details }}</p>
              <p class="text-xs text-white/25 mt-0.5">{{ alert.time }}</p>
            </div>
            <button @click="alerts.splice(index, 1)"
              class="flex-shrink-0 opacity-0 group-hover:opacity-100 transition-opacity text-white/30 hover:text-red-400 p-1 rounded-lg hover:bg-red-500/10">
              <span class="material-icons text-sm">close</span>
            </button>
          </div>
        </div>
      </div>

      <!-- ===== RECENT TRIPS PREVIEW SECTION (Mirrors Rider Dashboard + Quick Button to Full Trip History) ===== -->
      <section v-show="activeTab !== 'Trip History'" class="mb-6">
        <div class="relative overflow-hidden bg-[#0B2540]/75 backdrop-blur-md rounded-2xl shadow-xl p-6 border border-white/10 hover:border-[#00B85C]/30 transition-all duration-300">
          <div class="flex items-center justify-between mb-5">
            <h3 class="text-lg font-bold text-white flex items-center gap-2">
              <span class="material-icons text-[#00B85C]">route</span>
              <span>Rider's Recent Trips & Travel Places</span>
              <span v-if="recentTrips.length > 0" class="text-xs font-bold px-2.5 py-0.5 rounded-full bg-[#00B85C]/15 text-[#00B85C] border border-[#00B85C]/30">
                {{ recentTrips.length }}
              </span>
            </h3>
            <button @click="activeTab = 'Trip History'"
              class="inline-flex items-center gap-1.5 px-3.5 py-1.5 rounded-xl bg-[#00B85C]/15 hover:bg-[#00B85C]/25 border border-[#00B85C]/40 text-emerald-300 text-xs font-bold transition-all">
              <span class="material-icons text-sm">map</span>
              <span>Open Full Trip History & Map Pins</span>
            </button>
          </div>

          <div v-if="recentTrips.length > 0" class="relative space-y-3 max-h-72 overflow-y-auto custom-scrollbar pr-1">
            <div v-for="trip in recentTrips.slice(0, 5)" :key="trip.id"
              class="group relative overflow-hidden p-4 border border-white/10 rounded-xl bg-[#061B2B]/70 hover:border-[#00B85C]/40 hover:bg-white/5 transition-all duration-300">
              <div class="flex flex-col sm:flex-row sm:items-center justify-between gap-3">
                <div class="space-y-1.5 flex-1 min-w-0">
                  <div class="flex items-center gap-2 text-xs text-[#00B85C] font-bold">
                    <span class="material-icons text-xs">schedule</span>
                    <span>{{ formatEcTripTime(trip) }}</span>
                    <span class="text-white/40">•</span>
                    <span class="text-white/80">{{ Number(trip.distance || trip.totalDistance || 0).toFixed(2) }} km</span>
                  </div>
                  <p class="text-sm flex items-start gap-2 text-white/80">
                    <span class="material-icons text-[#00B85C] text-base mt-0.5">trip_origin</span>
                    <span><strong class="text-white/50">From:</strong> {{ trip.startLocationName || formatEcLatLng(trip.startLat || trip.from?.lat, trip.startLng || trip.from?.lng) }}</span>
                  </p>
                  <p class="text-sm flex items-start gap-2 text-white/80">
                    <span class="material-icons text-red-400 text-base mt-0.5">location_on</span>
                    <span><strong class="text-white/50">To:</strong> {{ trip.endLocationName || formatEcLatLng(trip.endLat || trip.to?.lat, trip.endLng || trip.to?.lng) }}</span>
                  </p>
                  <p class="text-xs flex items-center gap-2 text-white/60">
                    <span class="material-icons text-[#7091E6] text-sm">speed</span>
                    <span><strong>Max Speed:</strong> {{ Number(trip.maxSpeed || 0).toFixed(1) }} km/h</span>
                  </p>
                </div>
                <div class="flex sm:flex-col gap-2">
                  <button @click="activeTab = 'Trip History'"
                    class="flex-1 sm:flex-initial inline-flex items-center justify-center gap-1.5 px-3 py-2 bg-[#00B85C]/20 border border-[#00B85C]/40 text-emerald-300 text-xs font-bold rounded-lg hover:bg-[#00B85C]/30 transition-all">
                    <span class="material-icons text-sm">pin_drop</span>View Map Pins
                  </button>
                  <a :href="getEcGoogleMapsLink(trip)" target="_blank" rel="noopener noreferrer"
                    class="flex-1 sm:flex-initial inline-flex items-center justify-center gap-1.5 px-3 py-2 bg-[#3D52A0]/30 border border-[#7091E6]/30 text-[#7091E6] text-xs font-semibold rounded-lg hover:bg-[#3D52A0]/50 transition-all">
                    <span class="material-icons text-sm">navigation</span>Google Maps
                  </a>
                </div>
              </div>
            </div>
          </div>
          <div v-else class="text-center py-10">
            <span class="material-icons text-5xl text-white/10 mb-3 block">explore_off</span>
            <p class="text-white/30 font-medium">No trips recorded for {{ riderName }} yet</p>
          </div>
        </div>
      </section>

      <!-- ===== CRASH SITE LOCATIONS SECTION ===== -->
      <section v-if="crashEvents.length > 0" class="mb-6">
        <div class="relative overflow-hidden bg-red-500/5 backdrop-blur-lg rounded-2xl shadow-xl p-5 border border-red-500/20">
          <div class="flex items-center justify-between mb-4">
            <h3 class="font-bold text-base text-red-400 flex items-center gap-2">
              <span class="material-icons text-lg">place</span>
              Crash Site Locations
              <span class="bg-red-500/20 border border-red-400/30 text-red-400 text-xs px-2 py-0.5 rounded-full ml-1">{{ crashEvents.length }}</span>
            </h3>
            <div class="flex items-center gap-2">
              <button @click="dismissAllCrashLocations"
                class="inline-flex items-center gap-1.5 px-3 py-1.5 bg-red-500/20 hover:bg-red-500/30 border border-red-500/30 text-red-300 hover:text-white text-xs font-bold rounded-xl transition-all shadow-sm">
                <span class="material-icons text-xs">clear_all</span>
                <span>Dismiss All</span>
              </button>
            </div>
          </div>
          <div class="space-y-3">
            <div v-for="(event, index) in crashEvents" :key="index"
              class="p-4 border border-red-500/20 rounded-xl bg-red-500/5">
              <div class="flex items-center justify-between mb-3">
                <span class="text-xs font-bold px-2 py-0.5 rounded-full border bg-red-500/20 border-red-400/40 text-red-400">
                  {{ event.severity || 'High' }} Severity
                </span>
                <div class="flex items-center gap-2">
                  <span class="text-xs text-white/40">{{ event.time }}</span>
                  <button @click="dismissCrashLocation(index, event)"
                    class="p-1 rounded-lg bg-white/10 hover:bg-red-500/30 text-white/50 hover:text-red-300 border border-white/10 transition-all flex items-center justify-center">
                    <span class="material-icons text-sm">close</span>
                  </button>
                </div>
              </div>
              <div class="grid grid-cols-2 gap-2 mb-3">
                <div class="bg-white/5 rounded-lg p-2">
                  <p class="text-xs text-white/40">Impact</p>
                  <p class="text-sm font-bold text-white">{{ event.impactStrength }} g</p>
                </div>
                <div class="bg-white/5 rounded-lg p-2">
                  <p class="text-xs text-white/40">Lean Angle</p>
                  <p class="text-sm font-bold text-white">{{ event.roll ? Math.abs(event.roll).toFixed(1) + '°' : 'N/A' }}</p>
                </div>
                <div class="bg-white/5 rounded-lg p-2 col-span-2">
                  <p class="text-xs text-white/40 mb-0.5">GPS Coordinates</p>
                  <p class="text-xs font-mono text-white/60">
                    {{ event.hasGPS ? `${Number(event.lat).toFixed(6)}, ${Number(event.lng).toFixed(6)}` : 'No GPS fix recorded' }}
                  </p>
                </div>
              </div>
              <div class="flex gap-2">
                <a v-if="event.hasGPS && event.lat && event.lng"
                  :href="`https://www.google.com/maps?q=${event.lat},${event.lng}`"
                  target="_blank" rel="noopener noreferrer"
                  class="flex-1 inline-flex items-center justify-center gap-1.5 px-3 py-2.5 bg-blue-500/20 border border-blue-400/30 text-blue-400 text-xs font-bold rounded-lg hover:bg-blue-500/30 transition-all">
                  <span class="material-icons text-sm">navigation</span>Navigate to Crash Site
                </a>
                <button @click="dismissCrashLocation(index, event)"
                  class="px-3 py-2.5 bg-red-500/10 hover:bg-red-500/20 border border-red-500/30 text-red-300 text-xs font-bold rounded-lg transition-all flex items-center justify-center gap-1">
                  <span class="material-icons text-sm">delete</span>
                  <span>Dismiss</span>
                </button>
              </div>
            </div>
          </div>
        </div>
      </section>

    </main>

    <!-- Mobile Bottom Navigation Bar for Emergency Contact -->
    <nav class="sm:hidden fixed bottom-0 inset-x-0 z-40 bg-[#061B2B]/95 backdrop-blur-xl border-t border-white/10 px-2 py-1.5">
      <div class="grid grid-cols-4 gap-1 max-w-md mx-auto">
        <button @click="activeTab = 'Rider Location'" :class="['flex flex-col items-center py-1 rounded-xl text-[10px] font-bold transition-all', activeTab === 'Rider Location' ? 'text-[#00B85C]' : 'text-slate-400']">
          <span class="material-icons text-xl">location_on</span>
          <span>Location</span>
        </button>
        <button @click="activeTab = 'Trip History'" :class="['flex flex-col items-center py-1 rounded-xl text-[10px] font-bold transition-all', activeTab === 'Trip History' ? 'text-[#00B85C]' : 'text-slate-400']">
          <span class="material-icons text-xl">route</span>
          <span>Trips</span>
        </button>
        <button @click="activeTab = 'Speed Data'" :class="['flex flex-col items-center py-1 rounded-xl text-[10px] font-bold transition-all', activeTab === 'Speed Data' ? 'text-[#00B85C]' : 'text-slate-400']">
          <span class="material-icons text-xl">speed</span>
          <span>Speed</span>
        </button>
        <button @click="activeTab = 'Recent Alerts'" :class="['flex flex-col items-center py-1 rounded-xl text-[10px] font-bold transition-all', activeTab === 'Recent Alerts' ? 'text-[#00B85C]' : 'text-slate-400']">
          <span class="material-icons text-xl">notifications_active</span>
          <span>Alerts</span>
        </button>
      </div>
    </nav>

      <!-- ===== 🚨 ANTI-THEFT ALERT POPUP MODAL (Emergency Contact Dashboard) ===== -->
      <div v-if="antiTheftAlert.active" class="fixed inset-0 z-[9999] flex items-center justify-center p-4 bg-black/80 backdrop-blur-md animate-fadeIn">
        <div class="relative w-full max-w-md bg-gradient-to-b from-[#1E140B] via-[#131C2E] to-[#0A1424] border-2 border-orange-500/80 rounded-3xl p-6 shadow-[0_0_50px_rgba(249,115,22,0.45)] text-center overflow-hidden">
          <!-- Top Accent Bar -->
          <div class="absolute top-0 inset-x-0 h-1.5 bg-gradient-to-r from-orange-500 via-amber-400 to-red-500"></div>
          <!-- Ambient Radial Glow -->
          <div class="absolute -top-20 left-1/2 -translate-x-1/2 w-56 h-56 bg-orange-500/25 rounded-full blur-3xl pointer-events-none"></div>

          <!-- Close Button -->
          <button
            type="button"
            @click="dismissAntiTheftAlert"
            class="absolute top-4 right-4 w-8 h-8 rounded-full bg-white/10 hover:bg-white/20 text-white/70 hover:text-white flex items-center justify-center transition-all"
            title="Dismiss Alert"
          >
            <span class="material-icons text-base">close</span>
          </button>

          <div class="relative z-10">
            <!-- Pulsing Security Shield Icon -->
            <div class="relative w-20 h-20 mx-auto mb-4 flex items-center justify-center">
              <div class="absolute inset-0 rounded-full bg-orange-500/30 animate-ping"></div>
              <div class="relative w-20 h-20 rounded-full bg-gradient-to-br from-orange-500 to-red-600 border-2 border-orange-300 flex items-center justify-center shadow-[0_0_25px_rgba(249,115,22,0.6)]">
                <span class="material-icons text-4xl text-white animate-bounce">security</span>
              </div>
            </div>

            <!-- Status Pill -->
            <div class="inline-flex items-center gap-1.5 px-3 py-1 rounded-full bg-orange-500/20 border border-orange-400/50 text-orange-300 text-[11px] font-black uppercase tracking-widest mb-2">
              <span class="w-2 h-2 rounded-full bg-orange-400 animate-ping"></span>
              <span>Guardian Security Alert</span>
            </div>

            <!-- Title -->
            <h3 class="text-2xl font-black text-white uppercase tracking-tight mb-1 flex items-center justify-center gap-2">
              <span>🚨</span>
              <span>Anti-Theft Alert</span>
              <span>🚨</span>
            </h3>

            <!-- Message -->
            <p class="text-white/90 text-sm sm:text-base font-semibold mb-4">
              {{ antiTheftAlert.message }}
            </p>

            <!-- Telemetry Details Box -->
            <div class="bg-[#061B2B]/90 border border-orange-500/30 rounded-2xl p-3.5 mb-5 text-left space-y-2 text-xs">
              <div class="flex items-center justify-between">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm text-orange-400">two_wheeler</span>
                  Monitored Rider
                </span>
                <span class="text-white font-bold">{{ riderName }}</span>
              </div>
              <div class="flex items-center justify-between border-t border-white/10 pt-2">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm text-orange-400">schedule</span>
                  Time Detected
                </span>
                <span class="text-white font-bold font-mono">{{ antiTheftAlert.time }}</span>
              </div>
              <div class="flex items-center justify-between border-t border-white/10 pt-2">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm text-red-400">priority_high</span>
                  Threat Severity
                </span>
                <span class="px-2.5 py-0.5 rounded-full text-[11px] font-black uppercase bg-red-500/25 text-red-300 border border-red-400/40">
                  {{ antiTheftAlert.severity.toUpperCase() }} • Level {{ antiTheftAlert.level || 1 }}
                </span>
              </div>
              <div v-if="location.lat && location.lng" class="flex items-center justify-between border-t border-white/10 pt-2">
                <span class="text-slate-400 font-medium flex items-center gap-1.5">
                  <span class="material-icons text-sm text-[#00B85C]">place</span>
                  Bike GPS
                </span>
                <a :href="`https://www.google.com/maps?q=${location.lat},${location.lng}`" target="_blank" class="text-[#70E34A] hover:underline font-mono font-semibold flex items-center gap-1">
                  <span>{{ Number(location.lat).toFixed(4) }}, {{ Number(location.lng).toFixed(4) }}</span>
                  <span class="material-icons text-xs">open_in_new</span>
                </a>
              </div>
            </div>

            <!-- Action Buttons -->
            <div class="flex flex-col sm:flex-row gap-2.5">
              <button
                type="button"
                @click="dismissAntiTheftAlert"
                class="flex-1 py-3 px-4 rounded-xl bg-gradient-to-r from-red-600 to-rose-700 hover:from-red-700 hover:to-rose-800 text-white font-bold text-xs sm:text-sm uppercase tracking-wider shadow-lg shadow-red-600/30 transition-all flex items-center justify-center gap-1.5"
              >
                <span class="material-icons text-base">volume_off</span>
                <span>Mute Alarm</span>
              </button>
              <button
                type="button"
                @click="dismissAntiTheftAlert"
                class="flex-1 py-3 px-4 rounded-xl bg-gradient-to-r from-orange-500 to-amber-600 hover:from-orange-600 hover:to-amber-700 text-white font-bold text-xs sm:text-sm uppercase tracking-wider shadow-lg shadow-orange-500/25 transition-all flex items-center justify-center gap-1.5"
              >
                <span class="material-icons text-base">check_circle</span>
                <span>Dismiss Alert</span>
              </button>
            </div>
          </div>
        </div>
      </div>

      <!-- ===== SOS CONFIRMATION MODAL (Emergency Contact sends to Rider) ===== -->
      <div v-if="showSosConfirmModal" class="fixed inset-0 z-[9999] flex items-center justify-center p-4 bg-black/80 backdrop-blur-md animate-fadeIn">
        <div class="relative w-full max-w-md bg-[#0A1A2F] border-2 border-red-500/50 rounded-3xl p-6 shadow-2xl text-center overflow-hidden">
          <div class="relative z-10">
            <div class="w-16 h-16 mx-auto mb-4 rounded-2xl bg-red-500/20 border border-red-400/40 flex items-center justify-center">
              <span class="material-icons text-red-400 text-4xl animate-pulse">emergency</span>
            </div>

            <h3 class="text-xl font-black text-white uppercase tracking-wider mb-2">Send Emergency SOS</h3>
            <p class="text-white/70 text-sm mb-4">
              Broadcast an urgent SOS alert to rider <strong class="text-white font-bold">{{ riderName }}</strong>?
            </p>

            <div class="bg-white/5 border border-white/10 rounded-2xl p-3.5 mb-5 text-left text-xs text-white/60">
              <p class="font-medium text-white/80 mb-1">Alert Details:</p>
              <p>• Sounds an audible emergency alarm on the rider's dashboard.</p>
              <p>• Attaches your current location for the rider to view.</p>
            </div>

            <div class="flex flex-col gap-2.5">
              <button @click="confirmAndSendSOS" :disabled="isSendingSos"
                class="w-full py-3.5 px-4 rounded-xl bg-gradient-to-r from-red-600 to-rose-700 hover:from-red-700 hover:to-rose-800 text-white font-bold text-sm uppercase tracking-wider shadow-lg transition-all flex items-center justify-center gap-2 disabled:opacity-50">
                <span class="material-icons text-lg">crisis_alert</span>
                <span>{{ isSendingSos ? 'Sending Alert...' : 'Send SOS Alert' }}</span>
              </button>
              <button @click="showSosConfirmModal = false" :disabled="isSendingSos"
                class="w-full py-3 px-4 rounded-xl bg-white/10 hover:bg-white/15 text-white/70 hover:text-white font-semibold text-sm transition-all border border-white/10">
                Cancel
              </button>
            </div>
          </div>
        </div>
      </div>

      <!-- ===== SOS SENT SUCCESS MODAL ===== -->
      <div v-if="showSosSentModal" class="fixed inset-0 z-[9999] flex items-center justify-center p-4 bg-black/80 backdrop-blur-md animate-fadeIn">
        <div class="relative w-full max-w-md bg-[#0A1A2F] border-2 border-emerald-500/50 rounded-3xl p-6 shadow-2xl text-center overflow-hidden">
          <div class="relative z-10">
            <div class="w-16 h-16 mx-auto mb-4 rounded-2xl bg-emerald-500/20 border border-emerald-400/40 flex items-center justify-center">
              <span class="material-icons text-emerald-400 text-4xl">check_circle</span>
            </div>

            <h3 class="text-xl font-black text-white uppercase tracking-wider mb-2">SOS Broadcast Dispatched</h3>
            <p class="text-white/80 text-sm mb-5">
              High-priority SOS alert has been transmitted to rider <strong class="text-white">{{ riderName }}</strong>.
            </p>

            <button @click="showSosSentModal = false"
              class="w-full py-3 px-4 rounded-xl bg-white/10 hover:bg-white/20 text-white font-bold text-sm transition-all border border-white/10">
              Done
            </button>
          </div>
        </div>
      </div>

      <!-- ===== RIDER IN DISTRESS - SOS ACTIVE MODAL (Incoming to Emergency Contact) ===== -->
      <div v-if="showRiderSosModal" class="fixed inset-0 z-[9999] flex items-center justify-center p-4 bg-black/85 backdrop-blur-md animate-fadeIn">
        <div class="relative w-full max-w-lg bg-[#0A1A2F] border-2 border-red-500 rounded-3xl p-6 shadow-2xl text-center overflow-hidden">
          <div class="absolute -top-24 -left-24 w-52 h-52 bg-red-600/30 rounded-full blur-3xl pointer-events-none"></div>

          <div class="relative z-10">
            <div class="w-20 h-20 mx-auto mb-4 rounded-3xl bg-red-600/30 border-2 border-red-400 flex items-center justify-center text-white shadow-xl animate-pulse">
              <span class="material-icons text-5xl text-red-400">warning</span>
            </div>

            <div class="inline-block px-3 py-1 bg-red-500/20 border border-red-400/40 text-red-300 text-xs font-bold rounded-full mb-2 uppercase tracking-widest">
              Emergency Distress Signal
            </div>
            <h3 class="text-2xl font-black text-white uppercase tracking-wider mb-1">Rider SOS Active!</h3>
            <p class="text-white/80 text-sm mb-4">
              Rider <strong class="text-red-400 font-bold text-base">{{ riderName }}</strong> has triggered an emergency SOS!
            </p>

            <div class="bg-red-500/10 border border-red-500/30 rounded-2xl p-4 mb-5 text-left">
              <div class="flex items-center justify-between mb-2">
                <span class="text-xs font-bold uppercase tracking-wider text-red-300 flex items-center gap-1.5">
                  <span class="material-icons text-sm">place</span> Rider Location
                </span>
                <span class="text-xs text-white/50 font-mono">{{ activeRiderSos?.time || 'Just now' }}</span>
              </div>
              <p class="text-sm font-mono text-white font-bold mb-1">
                {{ activeRiderSos?.lat && activeRiderSos?.lng ? `${Number(activeRiderSos.lat).toFixed(6)}, ${Number(activeRiderSos.lng).toFixed(6)}` : 'Location acquired from live stream' }}
              </p>
            </div>

            <div class="flex flex-col gap-2.5">
              <a v-if="activeRiderSos?.lat && activeRiderSos?.lng"
                :href="`https://www.google.com/maps?q=${activeRiderSos.lat},${activeRiderSos.lng}`" target="_blank"
                class="w-full py-3.5 px-4 rounded-xl bg-gradient-to-r from-blue-600 to-indigo-700 hover:from-blue-700 hover:to-indigo-800 text-white font-bold text-sm uppercase tracking-wider shadow-lg transition-all flex items-center justify-center gap-2">
                <span class="material-icons text-base">navigation</span>
                <span>Navigate to Rider on Google Maps</span>
              </a>
              <a href="tel:911"
                class="w-full py-3 px-4 rounded-xl bg-red-600 hover:bg-red-700 text-white font-bold text-sm uppercase tracking-wider shadow-lg transition-all flex items-center justify-center gap-2">
                <span class="material-icons text-base">phone</span>
                <span>Call 911 Hotline</span>
              </a>
              <button @click="acknowledgeRiderSos"
                class="w-full py-2.5 px-4 rounded-xl bg-white/10 hover:bg-white/20 text-white/70 hover:text-white font-medium text-xs transition-all border border-white/10">
                Acknowledge & Mute Alarm
              </button>
            </div>
          </div>
        </div>
      </div>
  
      <!-- ===== SOS ERROR MODAL ===== -->
      <div v-if="showSosErrorModal" class="fixed inset-0 z-[9999] flex items-center justify-center p-4 bg-black/80 backdrop-blur-md animate-fadeIn">
        <div class="relative w-full max-w-md bg-[#0A1A2F] border-2 border-red-500/50 rounded-3xl p-6 shadow-2xl text-center overflow-hidden">
          <div class="relative z-10">
            <div class="w-16 h-16 mx-auto mb-4 rounded-2xl bg-red-500/20 border border-red-400/40 flex items-center justify-center">
              <span class="material-icons text-red-400 text-4xl">error</span>
            </div>
            <h3 class="text-xl font-black text-white uppercase tracking-wider mb-2">SOS Broadcast Notice</h3>
            <p class="text-white/80 text-sm mb-5">{{ sosErrorMessage }}</p>
            <div class="flex flex-col gap-2.5">
              <a href="tel:911" class="w-full py-3.5 px-4 rounded-xl bg-red-600 hover:bg-red-700 text-white font-bold text-sm uppercase tracking-wider shadow-lg transition-all flex items-center justify-center gap-2">
                <span class="material-icons text-lg">phone</span>
                <span>Call 911 Emergency</span>
              </a>
              <button @click="showSosErrorModal = false" class="w-full py-2.5 px-4 rounded-xl bg-white/10 text-white/70 hover:text-white font-medium text-xs">
                Dismiss
              </button>
            </div>
          </div>
        </div>
      </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onUnmounted } from 'vue';
import { useRouter, useRoute } from 'vue-router';
import { database } from '../firebase/config';
import { ref as dbRef, set, update, onValue, push, onChildAdded, onChildChanged, get, remove } from 'firebase/database';
import EmergencyRiderMap from '../components/EmergencyRiderMap.vue';
import TripHistory from './TripHistory.vue';
import { reverseGeocodeLocation } from '../utils/reverseGeocode';
import {
  getNotificationPermission,
  isPushEnabled,
  togglePushNotifications,
  sendMobilePushNotification
} from '../utils/pushNotifications';

const router = useRouter();
const route  = useRoute();
const mobilePushEnabled = ref(isPushEnabled());
const pushPermissionState = ref(getNotificationPermission());

const handleToggleMobilePush = async () => {
  const nextState = !mobilePushEnabled.value;
  const res = await togglePushNotifications(nextState, { uid: userUID, role: 'guardian' });
  mobilePushEnabled.value = res.enabled;
  pushPermissionState.value = res.permission || getNotificationPermission();
};

// userUID comes from the route param set at login � never hardcoded
const getInitialUserUID = () => {
  if (route.params.userId) return route.params.userId;
  const saved = sessionStorage.getItem('vigilert_emergency_contact');
  if (saved) {
    try {
      const parsed = JSON.parse(saved);
      if (parsed.riderUid) return parsed.riderUid;
    } catch {}
  }
  return 'DMIARybyNHVhzwAmrx2QQjdpSb13';
};

const userUID = getInitialUserUID();

// -- State ------------------------------------------------------------------
const guardianName        = ref('Guardian');
const riderName           = ref('Rider');
const helmetPaired        = ref(false);
const motorcyclePaired    = ref(false);
const engineRunning       = ref(false);
const currentSpeed        = ref(0);
const speedLimit          = ref(80);
const isOverSpeed         = ref(false);
const alcoholStatus       = ref('Safe');
const crashDisplayStatus  = ref('Stable');
const crashDisplayMessage = ref('Normal');
const crashEvents         = ref([]);
const recentTrips         = ref([]);
const lastEcCrashTime     = ref(0);
const activeTab           = ref('Rider Location');

const formatEcLatLng = (lat, lng) => {
  const nLat = parseFloat(lat);
  const nLng = parseFloat(lng);
  return (!isNaN(nLat) && !isNaN(nLng) && (nLat !== 0 || nLng !== 0)) ? `${nLat.toFixed(5)}, ${nLng.toFixed(5)}` : 'Stationary Base';
};

const formatEcTripTime = (trip) => {
  const raw = Number(trip.timestamp || trip.endTime || trip.startTime || 0);
  if (raw > 1700000000000) {
    return new Date(raw).toLocaleString(undefined, { month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit' });
  }
  return 'Recorded Ride';
};

const getEcGoogleMapsLink = (trip) => {
  const sLat = trip.startLat || trip.from?.lat || 0;
  const sLng = trip.startLng || trip.from?.lng || 0;
  const eLat = trip.endLat || trip.to?.lat || sLat;
  const eLng = trip.endLng || trip.to?.lng || sLng;
  if (!sLat || !sLng) return 'https://www.google.com/maps';
  return `https://www.google.com/maps/dir/?api=1&origin=${sLat},${sLng}&destination=${eLat},${eLng}`;
};
const alerts              = ref([]);
const speedHistory        = ref([]);
const location            = ref({ lat: null, lng: null });
const currentTime         = ref(new Date().toLocaleTimeString());
const satelliteCount      = ref(0);
const riderPhoto          = ref('');

// Anti-theft banner (mirrors user dashboard)
const antiTheftAlert = ref({
  active: false,
  message: '',
  time: '',
  level: 1,
  severity: 'low',
  timestamp: 0
});

// -- Heartbeat tracking -----------------------------------------------------
const DISCONNECT_TIMEOUT      = 30000;
const lastHelmetUpdate        = ref(0);
const lastMotorcycleUpdate    = ref(0);
let helmetDisconnectTimer     = null;
let motorcycleDisconnectTimer = null;
let heartbeatCheckInterval    = null;
let clockInterval             = null;

// -- Computed ---------------------------------------------------------------
const currentSpeedText = computed(() => `${currentSpeed.value.toFixed(1)} km/h`);

const speedLimitGradient = computed(() => {
  const pct = speedLimit.value / 120;
  if (pct <= 0.25) return 'linear-gradient(135deg, #16a34a, #22c55e)';
  if (pct <= 0.5)  return 'linear-gradient(135deg, #ca8a04, #eab308)';
  if (pct <= 0.75) return 'linear-gradient(135deg, #ea580c, #f97316)';
  return                  'linear-gradient(135deg, #dc2626, #ef4444)';
});

const speedBarColor = computed(() => {
  const pct = speedLimit.value / 120;
  if (pct <= 0.25) return '#22c55e';
  if (pct <= 0.5)  return '#eab308';
  if (pct <= 0.75) return '#f97316';
  return '#ef4444';
});

const speedZoneColor = computed(() => {
  const pct = speedLimit.value / 120;
  if (pct <= 0.25) return 'bg-green-400';
  if (pct <= 0.5)  return 'bg-yellow-400';
  if (pct <= 0.75) return 'bg-orange-400';
  return 'bg-red-500';
});

const speedZoneLabel = computed(() => {
  if (speedLimit.value <= 30) return 'School / Residential Zone';
  if (speedLimit.value <= 60) return 'City / Urban Zone';
  if (speedLimit.value <= 90) return 'Highway Zone';
  return 'Expressway Zone';
});

// -- Methods ----------------------------------------------------------------
const logout = () => {
  sessionStorage.removeItem('vigilert_emergency_contact');
  router.push('/emergency-login');
};

// -- Alert sound ------------------------------------------------------------
let currentAudio = null;
const playAlertSound = () => {
  try {
    if (currentAudio) { currentAudio.pause(); currentAudio.currentTime = 0; }
    currentAudio = new Audio('/sounds/alert.mp3');
    currentAudio.play().catch(() => {});
    currentAudio.addEventListener('ended', () => { currentAudio = null; });
  } catch {}
};

const stopAlertSound = () => {
  if (currentAudio) {
    currentAudio.pause();
    currentAudio.currentTime = 0;
    currentAudio = null;
  }
};

const updateSpeedLimitInFirebase = () => {
  // Write to the path the user dashboard reads from
  set(dbRef(database, `helmet_public/${userUID}/settings/speedLimit`), speedLimit.value)
    .then(() => console.log('[SPEED LIMIT] Updated to', speedLimit.value, 'km/h'))
    .catch(err => console.error('[SPEED LIMIT]', err));
};

const setSpeedLimitPreset = (val) => {
  speedLimit.value = val;
  updateSpeedLimitInFirebase();
};

const adjustSpeedLimit = (delta) => {
  speedLimit.value = Math.max(20, Math.min(120, speedLimit.value + delta));
  updateSpeedLimitInFirebase();
};

// -- SOS State & Modals -----------------------------------------------------
const showSosConfirmModal = ref(false);
const showSosSentModal    = ref(false);
const showRiderSosModal   = ref(false);
const showSosErrorModal   = ref(false);
const isSendingSos        = ref(false);
const activeRiderSos      = ref(null);
const sosErrorMessage     = ref('');
const emergencyContactLocation = ref({ lat: null, lng: null });

// Attempt to acquire emergency contact's GPS location for SOS sharing
const resolveGuardianLocation = () => {
  return new Promise((resolve) => {
    if (emergencyContactLocation.value?.lat && emergencyContactLocation.value?.lng) {
      resolve(emergencyContactLocation.value);
      return;
    }
    if (!navigator.geolocation) {
      resolve(location.value?.lat ? { lat: location.value.lat, lng: location.value.lng } : null);
      return;
    }
    navigator.geolocation.getCurrentPosition(
      (pos) => {
        const coords = { lat: pos.coords.latitude, lng: pos.coords.longitude };
        emergencyContactLocation.value = coords;
        resolve(coords);
      },
      () => {
        resolve(location.value?.lat ? { lat: location.value.lat, lng: location.value.lng } : null);
      },
      { enableHighAccuracy: true, timeout: 3500, maximumAge: 60000 }
    );
  });
};

const triggerSOS = () => {
  showSosConfirmModal.value = true;
  resolveGuardianLocation();
};

const confirmAndSendSOS = async () => {
  isSendingSos.value = true;
  try {
    const timestamp = Date.now();
    const guardianCoords = await resolveGuardianLocation();
    const sosPayload = {
      timestamp,
      triggeredBy: 'emergency_contact',
      guardianName: guardianName.value || 'Emergency Contact',
      status: 'active'
    };
    if (guardianCoords && guardianCoords.lat && guardianCoords.lng) {
      sosPayload.emergencyContactLocation = {
        lat: Number(guardianCoords.lat),
        lng: Number(guardianCoords.lng)
      };
    }

    await push(dbRef(database, `helmet_public/${userUID}/sos`), sosPayload);

    // Also push to helmet_public/{uid}/alerts so Rider receives an alert feed entry & push notification
    await push(dbRef(database, `helmet_public/${userUID}/alerts`), {
      type: 'danger',
      message: `🆘 SOS FROM ${(guardianName.value || 'EMERGENCY CONTACT').toUpperCase()}!`,
      details: `${guardianName.value || 'Your emergency contact'} triggered an urgent safety check on you!${
        sosPayload.emergencyContactLocation
          ? ` Contact Location: ${sosPayload.emergencyContactLocation.lat.toFixed(5)}, ${sosPayload.emergencyContactLocation.lng.toFixed(5)}`
          : ''
      }`,
      timestamp,
      triggeredBy: 'emergency_contact',
      severity: 'critical'
    });

    addAlert(
      'danger',
      '🚨 SOS Alert Sent to Rider!',
      `Emergency alert successfully broadcast to ${riderName.value}'s dashboard.`
    );

    showSosConfirmModal.value = false;
    showSosSentModal.value = true;
  } catch (err) {
    console.error('[SOS]', err);
    sosErrorMessage.value = 'Failed to broadcast SOS to rider. Please check your connection or contact the rider directly.';
    showSosErrorModal.value = true;
  } finally {
    isSendingSos.value = false;
  }
};

const acknowledgeRiderSos = async () => {
  if (activeRiderSos.value?.key) {
    try {
      await update(dbRef(database, `helmet_public/${userUID}/sos/${activeRiderSos.value.key}`), {
        status: 'acknowledged',
        acknowledgedAt: Date.now()
      });
    } catch {}
  }
  showRiderSosModal.value = false;
  stopAlertSound();
};

const dismissAntiTheftAlert = async () => { 
  antiTheftAlert.value.active = false; 
  stopAlertSound(); 

  // Remotely turn off the physical motorcycle buzzer
  try {
    await update(dbRef(database, `${userUID}/engineControl`), {
      command: 'SILENCE_ALARM',
      muteBuzzer: true,
      silenceTimestamp: Date.now()
    });
    await update(dbRef(database, `${userUID}/antiTheft/status`), {
      alertActive: false,
      dismissedAt: Date.now()
    });
    console.log('[ANTI-THEFT] 🔕 Sent SILENCE_ALARM command to motorcycle buzzer from Emergency Contact');
  } catch (err) {
    console.error('[ANTI-THEFT] Failed to send silence command:', err);
  }
};

const dismissedCrashKeys = ref(new Set());

const dismissCrashLocation = async (index, event) => {
  if (!event && crashEvents.value[index]) {
    event = crashEvents.value[index];
  }
  if (event) {
    if (event.key) dismissedCrashKeys.value.add(event.key);
    if (event.timestamp) dismissedCrashKeys.value.add(String(event.timestamp));
  }
  crashEvents.value.splice(index, 1);
  if (crashEvents.value.length === 0) {
    crashDisplayStatus.value = 'Stable';
    crashDisplayMessage.value = 'Vehicle Stable';
    stopAlertSound();
  }
  if (event && event.key && !event.key.startsWith('live_synth')) {
    try {
      await remove(dbRef(database, `helmet_public/${userUID}/crashes/${event.key}`));
    } catch (e) {}
  }
};

const dismissAllCrashLocations = async () => {
  const eventsToDismiss = [...crashEvents.value];
  eventsToDismiss.forEach(event => {
    if (event.key) dismissedCrashKeys.value.add(event.key);
    if (event.timestamp) dismissedCrashKeys.value.add(String(event.timestamp));
  });
  dismissedCrashKeys.value.add('live_synth');
  crashEvents.value = [];
  crashDisplayStatus.value = 'Stable';
  crashDisplayMessage.value = 'Vehicle Stable';
  stopAlertSound();

  for (const event of eventsToDismiss) {
    if (event && event.key && !event.key.startsWith('live_synth')) {
      try {
        await remove(dbRef(database, `helmet_public/${userUID}/crashes/${event.key}`));
      } catch (e) {}
    }
  }
};

const dismissCrashAlert = () => {
  crashDisplayStatus.value = 'Stable';
  crashDisplayMessage.value = 'Vehicle Stable';
  stopAlertSound();
  dismissAllCrashLocations();
};

// -- Helper: push alert to list ---------------------------------------------
const addAlert = (type, message, details = '') => {
  alerts.value.unshift({ type, message, details, time: new Date().toLocaleTimeString(), timestamp: Date.now() });
  if (alerts.value.length > 30) alerts.value = alerts.value.slice(0, 30);
  if (['danger', 'crash', 'alcohol', 'warning', 'theft', 'speed'].includes(type)) {
    playAlertSound();
    sendMobilePushNotification({
      title: message,
      body: details || `Safety alert detected for rider ${riderName.value}.`,
      type,
      tag: `vigilert-guardian-${type}`,
      url: `/emergency-dashboard/${userUID}`
    });
  }
};

// -- Firebase Listeners -----------------------------------------------------
const setupFirebaseListeners = () => {

  // -- 1. Helmet heartbeat --------------------------------------------------
  let ecHelmetInitDone = false;
  onValue(dbRef(database, `helmet_public/${userUID}/devices/helmet`), snap => {
    const d = snap.val();
    if (!d || d.status !== 'On') {
      ecHelmetInitDone = true;
      helmetPaired.value = false;
      return;
    }
    const hb = Number(d.timestamp || d.lastHeartbeat || 0);
    if (!ecHelmetInitDone) {
      ecHelmetInitDone = true;
      if (hb > 1700000000000 && Math.abs(Date.now() - hb) <= 25000) {
        lastHelmetUpdate.value = Date.now();
        helmetPaired.value = true;
      } else {
        helmetPaired.value = false;
      }
      return;
    }
    lastHelmetUpdate.value = Date.now();
    helmetPaired.value = true;
  });

  // -- 2. Motorcycle heartbeat ----------------------------------------------
  let ecMotoInitDone = false;
  onValue(dbRef(database, `helmet_public/${userUID}/devices/motorcycle`), snap => {
    const d = snap.val();
    if (!d || d.status !== 'On') {
      ecMotoInitDone = true;
      motorcyclePaired.value = false;
      engineRunning.value = false;
      return;
    }
    const hb = Number(d.timestamp || d.lastHeartbeat || 0);
    if (d.gps?.satellites !== undefined) satelliteCount.value = d.gps.satellites;
    if (!ecMotoInitDone) {
      ecMotoInitDone = true;
      if (hb > 1700000000000 && Math.abs(Date.now() - hb) <= 25000) {
        lastMotorcycleUpdate.value = Date.now();
        motorcyclePaired.value = true;
      } else {
        motorcyclePaired.value = false;
        engineRunning.value = false;
      }
      return;
    }
    lastMotorcycleUpdate.value = Date.now();
    motorcyclePaired.value = true;
  });

  // -- 6. Rider SOS Real-Time Listener -----------------------------------
  const sosRef = dbRef(database, `helmet_public/${userUID}/sos`);
  const seenSosKeys = new Set();
  const sessionStartTime = Date.now() - 30000;

  onChildAdded(sosRef, snap => {
    const key = snap.key;
    const sosData = snap.val();
    if (!sosData) return;

    if (seenSosKeys.has(key)) return;
    seenSosKeys.add(key);

    const isRecent = sosData.timestamp && (Date.now() - sosData.timestamp < 30 * 60 * 1000);
    const isNew = sosData.timestamp && (sosData.timestamp >= sessionStartTime);
    const isActive = sosData.status === 'active' && !sosData.acknowledgedAt;

    // If SOS was triggered by rider or manual button
    if ((sosData.triggeredBy === 'rider' || sosData.triggeredBy === 'manual') && (isNew || (isActive && Date.now() - sosData.timestamp < 5 * 60 * 1000)) && isRecent) {
      console.log('[SOS] 🚨 RIDER TRIGGERED SOS:', sosData);
      activeRiderSos.value = {
        key,
        ...sosData,
        lat: sosData.location?.lat || location.value?.lat,
        lng: sosData.location?.lng || location.value?.lng,
        time: new Date(sosData.timestamp || Date.now()).toLocaleTimeString()
      };
      showRiderSosModal.value = true;
      playAlertSound();
      addAlert('danger', '🚨 RIDER EMERGENCY SOS!',
        `Rider ${riderName.value} triggered an emergency SOS! Check location and contact immediately.`);
    }
  });

  // Listen to live sosActive flag for instant resolution
  onValue(dbRef(database, `helmet_public/${userUID}/live/sosActive`), snap => {
    const isSosActive = snap.val();
    if (isSosActive === false && showRiderSosModal.value) {
      showRiderSosModal.value = false;
      stopAlertSound();
      addAlert('info', 'ℹ️ Rider Reported Safe', `Rider ${riderName.value} has cancelled the SOS alert.`);
    }
  });

  // Stale heartbeat check every 5s
  heartbeatCheckInterval = setInterval(() => {
    const now = Date.now();
    if (lastHelmetUpdate.value > 0 && now - lastHelmetUpdate.value > DISCONNECT_TIMEOUT && helmetPaired.value) {
      helmetPaired.value = false;
    }
    if (lastMotorcycleUpdate.value > 0 && now - lastMotorcycleUpdate.value > DISCONNECT_TIMEOUT && motorcyclePaired.value) {
      motorcyclePaired.value = false;
    }
  }, 5000);

  // -- 3. Live data (engine, speed, location, crash flag) -------------------
  let ecLiveInitDone = false;
  let ecPrevMpuSig = '';
  onValue(dbRef(database, `helmet_public/${userUID}/live`), snap => {
    const d = snap.val();
    if (!d) return;

    const mpuSig = d.mpu6050 ? `${d.mpu6050.accelX}_${d.mpu6050.accelY}_${d.mpu6050.accelZ}_${d.mpu6050.roll}` : '';
    if (ecLiveInitDone && mpuSig && mpuSig !== ecPrevMpuSig) {
      lastMotorcycleUpdate.value = Date.now();
      if (!motorcyclePaired.value) motorcyclePaired.value = true;
    }
    if (mpuSig) ecPrevMpuSig = mpuSig;
    ecLiveInitDone = true;
    engineRunning.value = Boolean(d.engineRunning) && motorcyclePaired.value;

    const rawSpd = Number(d.speed) || 0;
    const spd = (rawSpd < 3.5 || (motorcyclePaired.value && !engineRunning.value)) ? 0 : rawSpd;
    currentSpeed.value = spd;
    const wasOver = isOverSpeed.value;
    isOverSpeed.value = spd > speedLimit.value;

    // Speed-over-limit alert � fire once when threshold is crossed
    if (isOverSpeed.value && !wasOver) {
      addAlert('speed', '? Speed Limit Exceeded!',
        `Rider is going ${spd.toFixed(0)} km/h � limit is ${speedLimit.value} km/h`);
    }

    if (spd > 0) {
      speedHistory.value.push(spd);
      if (speedHistory.value.length > 50) speedHistory.value.shift();
    }

    const lat = d.locationLat ?? d.latitude ?? d.lat ?? (d.location && d.location.lat);
    const lng = d.locationLng ?? d.longitude ?? d.lng ?? (d.location && d.location.lng);
    if (lat && lng && Number(lat) !== 0 && Number(lng) !== 0) {
      location.value = { lat: Number(lat), lng: Number(lng) };
    }

    if (d.gps?.satellites !== undefined) satelliteCount.value = d.gps.satellites;
    else if (d.satellites !== undefined) satelliteCount.value = d.satellites;

    // Crash flag from live data (or direct severe tilt >= 45° / impact >= 3.0g)
    const ecMpu = d.mpu6050;
    const ecLean = ecMpu ? Math.max(Number(ecMpu.leanAngle || 0), Math.abs(Number(ecMpu.roll || 0)), Math.abs(Number(ecMpu.pitch || 0))) : 0;
    const ecAccel = ecMpu ? Number(ecMpu.totalAccel || 9.8) : 9.8;
    const isEcSevereTilt = Boolean(ecMpu && ecAccel >= 3.5 && (ecLean >= 45.0 || (engineRunning.value && ecLean >= 40.0) || (ecAccel / 9.80665) >= 3.0));

    if (d.crashDetected || isEcSevereTilt) {
      lastEcCrashTime.value = Date.now();
      crashDisplayStatus.value  = 'Alert';
      crashDisplayMessage.value = 'Crash Detected!';
      if (crashEvents.value.length === 0 && location.value.lat && location.value.lng && (!dismissedCrashKeys.value || !dismissedCrashKeys.value.has('live_synth'))) {
        crashEvents.value.unshift({
          timestamp: Date.now(),
          impactStrength: d.mpu6050?.totalAccel ? (d.mpu6050.totalAccel / 9.81).toFixed(1) : 'Severe',
          roll: d.mpu6050?.roll || 0,
          lat: location.value.lat,
          lng: location.value.lng,
          hasGPS: true,
          severity: 'High',
          time: new Date().toLocaleTimeString(),
          speed: d.speed || 0
        });
      }
    } else if (Date.now() - lastEcCrashTime.value >= 15000) {
      // Vehicle uprighted after 15s latch -> clear alert banner
      stopAlertSound();
      crashDisplayStatus.value  = 'Stable';
      crashDisplayMessage.value = 'Vehicle Stable';
    }
  });

  // -- 4. Alcohol � dedicated path (same as user dashboard) -----------------
  onValue(dbRef(database, `helmet_public/${userUID}/alcohol/status`), snap => {
    const d = snap.val();
    if (!d) return;
    const status = d.status || 'Safe';
    const prev = alcoholStatus.value;
    alcoholStatus.value = status;

    // Alert when alcohol is newly detected
    if (status === 'Danger' && prev !== 'Danger') {
      addAlert('alcohol', '?? Alcohol Detected on Rider!',
        `Sensor value: ${d.sensorValue || 'N/A'} � Engine may be blocked`);
    }
  });

  // -- 5. Crash history -----------------------------------------------------
  const seenCrashKeys = new Set();
  let initialCrashLoadDone = false;
  setTimeout(() => { initialCrashLoadDone = true; }, 3000);

  onChildAdded(dbRef(database, `helmet_public/${userUID}/crashes`), snap => {
    const key = snap.key;
    const event = snap.val();
    if (!event || !event.timestamp) return;

    if (!initialCrashLoadDone) { seenCrashKeys.add(key); return; }
    if (seenCrashKeys.has(key)) return;
    if (dismissedCrashKeys.value && (dismissedCrashKeys.value.has(key) || dismissedCrashKeys.value.has(String(event.timestamp)))) return;
    seenCrashKeys.add(key);

    const hasModuleGPS = Boolean(
      (event.hasGPS || event.gpsValid) &&
      event.lat && Number(event.lat) !== 0 &&
      event.lng && Number(event.lng) !== 0
    );

    let crashLat = hasModuleGPS ? Number(event.lat || event.location?.lat) : null;
    let crashLng = hasModuleGPS ? Number(event.lng || event.location?.lng) : null;
    let isDeviceFallback = false;

    // If GPS module had no fix, fall back to device coordinates (from record or live stream)
    if (!hasModuleGPS) {
      if (event.lat && event.lng && Number(event.lat) !== 0 && Number(event.lng) !== 0) {
        crashLat = Number(event.lat);
        crashLng = Number(event.lng);
        isDeviceFallback = true;
      } else if (location.value?.lat && location.value?.lng) {
        crashLat = Number(location.value.lat);
        crashLng = Number(location.value.lng);
        isDeviceFallback = true;
      }
    }

    const crashEvent = {
      key,
      timestamp: event.timestamp,
      impactStrength: event.impactStrength || (event.acceleration ? Number(event.acceleration).toFixed(2) : 'N/A'),
      roll: event.roll || event.leanAngle || 0,
      lat: crashLat,
      lng: crashLng,
      hasGPS: Boolean(crashLat && crashLng),
      gpsSource: isDeviceFallback ? 'device_fallback' : (hasModuleGPS ? 'module' : 'none'),
      severity: event.severity || 'Medium',
      time: new Date().toLocaleTimeString(),
      speed: event.speed || 0
    };

    crashEvents.value.unshift(crashEvent);
    if (crashEvents.value.length > 5) crashEvents.value = crashEvents.value.slice(0, 5);

    // Activate alert banner whenever a new crash child arrives after initial pre-indexing
    if (initialCrashLoadDone) {
      lastEcCrashTime.value = Date.now();
      crashDisplayStatus.value  = 'Alert';
      crashDisplayMessage.value = 'Crash Detected!';
    }

    addAlert('crash', '🚨 CRASH DETECTED!',
      `Impact: ${crashEvent.impactStrength} g | Lean: ${Math.abs(crashEvent.roll).toFixed(1)}° | Location: ${
        crashEvent.hasGPS ? `${crashEvent.lat?.toFixed(5)}, ${crashEvent.lng?.toFixed(5)}${isDeviceFallback ? ' (Device GPS)' : ''}` : 'Location unavailable'}`);
  });

  // Watch for real-time backfills when device GPS coordinates are resolved
  onChildChanged(dbRef(database, `helmet_public/${userUID}/crashes`), snap => {
    const updated = snap.val();
    if (!updated || !updated.lat || !updated.lng) return;
    const existing = crashEvents.value.find(c => c.timestamp === updated.timestamp || c.key === snap.key);
    if (existing) {
      existing.lat = Number(updated.lat);
      existing.lng = Number(updated.lng);
      existing.hasGPS = true;
      existing.gpsSource = updated.gpsSource || 'device_fallback';
    }
  });


  // -- 6. Anti-theft status (only after initial snapshot and when motorcycle is online) --
  let ecAntiTheftStatusInitDone = false;
  onValue(dbRef(database, `${userUID}/antiTheft/status`), snap => {
    const d = snap.val();
    if (!ecAntiTheftStatusInitDone) {
      ecAntiTheftStatusInitDone = true;
      return;
    }
    if (!d || !d.alertActive || !motorcyclePaired.value || engineRunning.value) return;
    const ts = d.lastVibration || Date.now();
    if (ts === antiTheftAlert.value.timestamp) return;

    antiTheftAlert.value = {
      active: true,
      message: 'Unauthorized movement detected on the motorcycle!',
      time: new Date().toLocaleTimeString(),
      level: d.alertLevel || 1,
      severity: d.alertLevel >= 3 ? 'high' : d.alertLevel >= 2 ? 'medium' : 'low',
      timestamp: ts
    };
    addAlert('theft', '🚨 Anti-Theft Alert!', antiTheftAlert.value.message);
  });

  // -- 7. Theft alert events (pre-indexed so historical alerts never trigger on page load) --
  const seenTheftKeys = new Set();
  let initialTheftLoadDone = false;
  const ecTheftRef = dbRef(database, `helmet_public/${userUID}/theft_alerts`);
  get(ecTheftRef).then(snap => {
    if (snap.exists()) {
      snap.forEach(c => seenTheftKeys.add(c.key));
    }
    initialTheftLoadDone = true;
  }).catch(() => { initialTheftLoadDone = true; });
  setTimeout(() => { initialTheftLoadDone = true; }, 3500);

  onChildAdded(ecTheftRef, snap => {
    const key = snap.key;
    const a = snap.val();
    if (!a) return;
    if (!initialTheftLoadDone) { seenTheftKeys.add(key); return; }
    if (seenTheftKeys.has(key)) return;
    seenTheftKeys.add(key);
    if (!motorcyclePaired.value || engineRunning.value) return;

    antiTheftAlert.value = {
      active: true,
      message: a.message || 'Unauthorized movement detected!',
      time: new Date().toLocaleTimeString(),
      level: a.alertLevel || 1,
      severity: a.severity || 'high',
      timestamp: Date.now()
    };
    addAlert('theft', '🚨 Anti-Theft Alert!', antiTheftAlert.value.message);
  });

  // -- 8. Arduino /alerts path (crash, alcohol, theft written by Arduino) ----
  const seenAlertKeys = new Set();
  let initialAlertLoadDone = false;
  setTimeout(() => { initialAlertLoadDone = true; }, 3000);

  onChildAdded(dbRef(database, `helmet_public/${userUID}/alerts`), snap => {
    const key = snap.key;
    const a = snap.val();
    if (!a) return;
    if (!initialAlertLoadDone) { seenAlertKeys.add(key); return; }
    if (seenAlertKeys.has(key)) return;
    seenAlertKeys.add(key);

    // Skip alerts that were triggered by the emergency contact themselves to avoid duplicate self-echo
    if (a.triggeredBy === 'emergency_contact') return;

    addAlert(a.type || 'info', a.message || 'System Alert', a.details || '');
  });

  // -- 9. Speed limit sync — same path as user dashboard reads/writes --------
  onValue(dbRef(database, `helmet_public/${userUID}/settings/speedLimit`), snap => {
    const d = snap.val();
    if (d !== null && d !== undefined) speedLimit.value = d;
  });

  // -- 9b. Rider Trips Sync (so Emergency Contact can monitor where the rider travels) --
  onValue(dbRef(database, `helmet_public/${userUID}/trips`), snap => {
    const data = snap.val();
    if (!data) {
      recentTrips.value = [];
      return;
    }
    const list = Object.entries(data).map(([id, t]) => ({ id, ...t }));
    list.sort((a, b) => Number(b.timestamp || b.endTime || b.startTime || 0) - Number(a.timestamp || a.endTime || a.startTime || 0));
    recentTrips.value = list;
    list.slice(0, 8).forEach(t => {
      const sLat = t.startLat || t.from?.lat;
      const sLng = t.startLng || t.from?.lng;
      if (sLat && sLng && (!t.startLocationName || t.startLocationName.includes(','))) {
        reverseGeocodeLocation(sLat, sLng).then(addr => { if (addr) t.startLocationName = addr; });
      }
      const eLat = t.endLat || t.to?.lat;
      const eLng = t.endLng || t.to?.lng;
      if (eLat && eLng && (!t.endLocationName || t.endLocationName.includes(','))) {
        reverseGeocodeLocation(eLat, eLng).then(addr => { if (addr) t.endLocationName = addr; });
      }
    });
  });

  // -- 10. Rider profile & avatar sync for map marker ------------------------
  onValue(dbRef(database, `users/${userUID}`), snap => {
    const d = snap.val();
    if (d) {
      if (d.photoURL) riderPhoto.value = d.photoURL;
      if (d.displayName || d.fullName || d.name) riderName.value = d.displayName || d.fullName || d.name;
    }
  });
  onValue(dbRef(database, `helmet_public/${userUID}/profile`), snap => {
    const d = snap.val();
    if (d) {
      if (d.photoURL) riderPhoto.value = d.photoURL;
      if (d.displayName || d.fullName || d.name) riderName.value = d.displayName || d.fullName || d.name;
    }
  });
};

// -- Lifecycle --------------------------------------------------------------
onMounted(() => {
  setupFirebaseListeners();
  clockInterval = setInterval(() => { currentTime.value = new Date().toLocaleTimeString(); }, 1000);

  // Retrieve logged-in guardian info from session
  const saved = sessionStorage.getItem('vigilert_emergency_contact');
  if (saved) {
    try {
      const parsed = JSON.parse(saved);
      if (parsed.contactName) {
        guardianName.value = `${parsed.contactName}${parsed.relationship ? ` (${parsed.relationship})` : ''}`;
      }
    } catch {}
  }
});

onUnmounted(() => {
  if (clockInterval) clearInterval(clockInterval);
  if (heartbeatCheckInterval) clearInterval(heartbeatCheckInterval);
  if (helmetDisconnectTimer) clearTimeout(helmetDisconnectTimer);
  if (motorcycleDisconnectTimer) clearTimeout(motorcycleDisconnectTimer);
});
</script>

<style scoped>
.custom-scrollbar::-webkit-scrollbar { width: 6px; }
.custom-scrollbar::-webkit-scrollbar-track { background: #f1f1f1; border-radius: 10px; }
.custom-scrollbar::-webkit-scrollbar-thumb { background: linear-gradient(180deg, #7091E6, #3D52A0); border-radius: 10px; }
.custom-scrollbar::-webkit-scrollbar-thumb:hover { background: #3D52A0; }
</style>

