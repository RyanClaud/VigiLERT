<template>
  <div class="min-h-screen flex flex-col bg-[#061B2B] text-white pb-20 font-['Inter',sans-serif]">

    <!-- ===== ONBOARDING WELCOME BANNER (shown for newly registered users) ===== -->
    <div v-if="isOnboarding"
      class="relative overflow-hidden bg-[#0B2540]/90 border-b border-[#00B85C]/25 px-4 md:px-8 py-10 shadow-2xl">
      <div class="absolute inset-0 overflow-hidden pointer-events-none">
        <div class="absolute -top-24 -left-24 w-96 h-96 bg-[#00B85C]/10 rounded-full blur-3xl animate-pulse"></div>
        <div class="absolute -bottom-24 -right-24 w-96 h-96 bg-[#00B85C]/10 rounded-full blur-3xl animate-pulse" style="animation-delay:1s"></div>
      </div>
      <div class="relative max-w-4xl mx-auto text-center">
        <div class="inline-flex items-center justify-center w-20 h-20 bg-[#00B85C]/20 border border-[#00B85C]/40 rounded-full mb-5 shadow-xl">
          <img src="/vigilert-logo.png" alt="VigiLERT" class="w-12 h-12 object-contain filter drop-shadow" />
        </div>
        <h1 class="text-3xl md:text-4xl font-black text-white mb-3 tracking-tight">
          Welcome to Vigi<span class="text-[#00B85C]">LERT</span>! 🎉
        </h1>
        <p class="text-slate-300 text-sm md:text-base max-w-2xl mx-auto leading-relaxed">
          Your rider safety account is active. Learn how VigiLERT protects you on the road, install your hardware kit, and pair your Smart Helmet and Motorcycle modules.
        </p>
        <div class="flex flex-wrap justify-center gap-3 mt-6">
          <div class="bg-[#061B2B]/70 backdrop-blur-sm border border-[#00B85C]/30 rounded-xl px-4 py-2 flex items-center gap-2">
            <span class="material-icons text-[#00B85C] text-lg">check_circle</span>
            <span class="text-white text-xs font-semibold">1. Account Created</span>
          </div>
          <div class="bg-[#061B2B]/70 backdrop-blur-sm border border-amber-400/30 rounded-xl px-4 py-2 flex items-center gap-2">
            <span class="material-icons text-amber-400 text-lg">build_circle</span>
            <span class="text-white text-xs font-semibold">2. Install & Pair Kit</span>
          </div>
          <div class="bg-[#061B2B]/70 backdrop-blur-sm border border-white/10 rounded-xl px-4 py-2 flex items-center gap-2">
            <span class="material-icons text-white/40 text-lg">verified_user</span>
            <span class="text-slate-300 text-xs font-semibold">3. Ride Protected</span>
          </div>
        </div>
      </div>
    </div>

    <!-- ===== REGULAR HEADER (Settings / Setup Hub Mode) ===== -->
    <div v-else
      class="relative overflow-hidden bg-[#0B2540]/85 border-b border-[#00B85C]/25 py-7 px-4 md:px-8 shadow-2xl">
      <div class="absolute -top-24 -right-24 w-80 h-80 bg-[#00B85C]/10 rounded-full blur-3xl pointer-events-none"></div>
      <div class="relative max-w-5xl mx-auto flex flex-col sm:flex-row sm:items-center justify-between gap-4">
        <div class="flex items-center gap-4">
          <button @click="$router.back()" class="text-slate-300 hover:text-white transition-colors p-2.5 rounded-xl bg-white/5 border border-white/10">
            <span class="material-icons text-xl">arrow_back</span>
          </button>
          <div>
            <div class="flex items-center gap-2">
              <span class="px-2.5 py-0.5 rounded-full text-[10px] font-bold uppercase tracking-wider bg-[#00B85C]/15 text-[#00B85C] border border-[#00B85C]/30">
                VigiLERT Kit Manual & Provisioning
              </span>
            </div>
            <h1 class="text-2xl md:text-3xl font-black text-white tracking-tight mt-1">
              System Guide & Hardware Setup
            </h1>
            <p class="text-slate-300 text-xs sm:text-sm mt-0.5">
              How VigiLERT works, physical kit installation for new buyers, and wireless device pairing
            </p>
          </div>
        </div>

        <!-- Live Module Status Pill Summary -->
        <div class="flex items-center gap-2 bg-[#061B2B]/90 border border-white/10 rounded-2xl px-3.5 py-2.5 self-start sm:self-center">
          <div class="flex items-center gap-1.5">
            <span class="w-2 h-2 rounded-full" :class="isDeviceOnline('helmet') ? 'bg-[#00B85C] animate-ping' : 'bg-slate-500'"></span>
            <span class="text-xs font-semibold" :class="isDeviceOnline('helmet') ? 'text-emerald-300' : 'text-slate-400'">
              Helmet: {{ isDeviceOnline('helmet') ? 'Online' : 'Offline' }}
            </span>
          </div>
          <span class="text-white/20">•</span>
          <div class="flex items-center gap-1.5">
            <span class="w-2 h-2 rounded-full" :class="isDeviceOnline('motorcycle') ? 'bg-[#00B85C] animate-ping' : 'bg-slate-500'"></span>
            <span class="text-xs font-semibold" :class="isDeviceOnline('motorcycle') ? 'text-emerald-300' : 'text-slate-400'">
              Motorcycle: {{ isDeviceOnline('motorcycle') ? 'Online' : 'Offline' }}
            </span>
          </div>
        </div>
      </div>
    </div>

    <!-- ===== MAIN CONTENT CONTAINER ===== -->
    <div class="max-w-5xl mx-auto w-full px-4 py-6 space-y-6">

      <!-- ===== 3-TAB NAVIGATION BAR ===== -->
      <div class="bg-[#0B2540]/90 border border-white/10 rounded-2xl p-1.5 grid grid-cols-1 sm:grid-cols-3 gap-1.5 shadow-xl">
        <button
          v-for="tab in tabs"
          :key="tab.id"
          @click="activeTab = tab.id"
          :class="[
            'flex items-center justify-center gap-2.5 py-3 px-4 rounded-xl text-xs sm:text-sm font-bold transition-all',
            activeTab === tab.id
              ? 'bg-gradient-to-r from-[#00B85C] to-[#087A45] text-white shadow-lg shadow-[#00B85C]/25'
              : 'text-slate-300 hover:text-white hover:bg-white/5'
          ]"
        >
          <span class="material-icons text-lg">{{ tab.icon }}</span>
          <span>{{ tab.label }}</span>
        </button>
      </div>

      <!-- ======================================================================= -->
      <!-- TAB 1: HOW VIGILERT WORKS (SYSTEM ARCHITECTURE & SAFETY INTERLOCKS)    -->
      <!-- ======================================================================= -->
      <div v-if="activeTab === 'how-it-works'" class="space-y-6">

        <!-- Hero Overview Card -->
        <div class="bg-[#0B2540]/80 border border-white/10 rounded-3xl p-6 sm:p-8 shadow-xl backdrop-blur-md">
          <div class="flex flex-col md:flex-row md:items-center justify-between gap-4 pb-6 border-b border-white/10">
            <div>
              <span class="text-xs font-bold uppercase tracking-wider text-[#00B85C]">End-to-End IoT Ecosystem</span>
              <h2 class="text-xl sm:text-2xl font-black text-white mt-1">
                How the VigiLERT Smart Safety Ecosystem Works
              </h2>
              <p class="text-xs sm:text-sm text-slate-300 mt-1 max-w-2xl">
                VigiLERT combines two wireless ESP32 hardware modules with a real-time cloud dashboard and Emergency Contact portal to prevent drunk/unhelmeted riding, detect crashes within seconds, and protect your parked motorcycle from theft.
              </p>
            </div>
            <button
              @click="activeTab = 'installation'"
              class="self-start md:self-center px-4 py-2.5 rounded-xl bg-[#00B85C]/15 hover:bg-[#00B85C]/25 border border-[#00B85C]/40 text-[#00B85C] text-xs font-bold transition-all flex items-center gap-1.5 whitespace-nowrap"
            >
              <span>Next: Buyer Installation Guide</span>
              <span class="material-icons text-sm">arrow_forward</span>
            </button>
          </div>

          <!-- 3-Pillar Architecture Flow -->
          <div class="grid grid-cols-1 md:grid-cols-3 gap-4 mt-6">
            <!-- Pillar 1: Smart Helmet -->
            <div class="bg-[#061B2B]/90 border border-white/10 rounded-2xl p-5 relative overflow-hidden">
              <div class="flex items-center justify-between mb-3">
                <div class="w-11 h-11 rounded-xl bg-blue-500/15 border border-blue-400/30 flex items-center justify-center text-blue-400">
                  <span class="material-icons text-2xl">sports_motorsports</span>
                </div>
                <span class="text-[11px] font-bold px-2.5 py-0.5 rounded-full bg-blue-500/15 text-blue-300 border border-blue-400/25">
                  Module 1 • Helmet
                </span>
              </div>
              <h3 class="text-base font-bold text-white">Smart Helmet Module</h3>
              <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                Mounted inside the rider's helmet. Continuously monitors rider sobriety and helmet wear status before and during the trip.
              </p>
              <ul class="mt-3.5 space-y-2 text-xs text-slate-300 border-t border-white/10 pt-3">
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">science</span>
                  <span><strong>MQ-3 Alcohol Sensor:</strong> Breath alcohol detection near chin bar</span>
                </li>
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">sensors</span>
                  <span><strong>Wear / Buckle Sensor:</strong> Verifies helmet is worn securely</span>
                </li>
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">wifi</span>
                  <span><strong>ESP32 Wi-Fi Telemetry:</strong> Streams live status to Firebase & Bike</span>
                </li>
              </ul>
            </div>

            <!-- Pillar 2: Motorcycle Base Unit -->
            <div class="bg-[#061B2B]/90 border border-[#00B85C]/30 rounded-2xl p-5 relative overflow-hidden shadow-lg shadow-[#00B85C]/5">
              <div class="flex items-center justify-between mb-3">
                <div class="w-11 h-11 rounded-xl bg-[#00B85C]/15 border border-[#00B85C]/30 flex items-center justify-center text-[#00B85C]">
                  <span class="material-icons text-2xl">two_wheeler</span>
                </div>
                <span class="text-[11px] font-bold px-2.5 py-0.5 rounded-full bg-[#00B85C]/15 text-emerald-300 border border-[#00B85C]/30">
                  Module 2 • Motorcycle
                </span>
              </div>
              <h3 class="text-base font-bold text-white">Motorcycle Base Unit</h3>
              <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                Installed under the motorcycle seat and wired inline with the ignition switch. Controls engine power, crash sensing, GPS, GSM, and anti-theft alarm.
              </p>
              <ul class="mt-3.5 space-y-2 text-xs text-slate-300 border-t border-white/10 pt-3">
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">power_settings_new</span>
                  <span><strong>Ignition Relay (GPIO 13):</strong> Remote start/stop & safety kill-switch</span>
                </li>
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">explore</span>
                  <span><strong>MPU6050 + SW-420:</strong> G-force impact, lean angle & theft vibration</span>
                </li>
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">satellite_alt</span>
                  <span><strong>NEO-6M GPS + SIM800L GSM:</strong> 3D satellite tracking & SMS alerts</span>
                </li>
              </ul>
            </div>

            <!-- Pillar 3: Cloud & Emergency Portal -->
            <div class="bg-[#061B2B]/90 border border-white/10 rounded-2xl p-5 relative overflow-hidden">
              <div class="flex items-center justify-between mb-3">
                <div class="w-11 h-11 rounded-xl bg-purple-500/15 border border-purple-400/30 flex items-center justify-center text-purple-300">
                  <span class="material-icons text-2xl">cloud_sync</span>
                </div>
                <span class="text-[11px] font-bold px-2.5 py-0.5 rounded-full bg-purple-500/15 text-purple-300 border border-purple-400/25">
                  Cloud • Rider & Family
                </span>
              </div>
              <h3 class="text-base font-bold text-white">Rider & Guardian Dashboards</h3>
              <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                Real-time Progressive Web App (PWA) for the rider and a dedicated monitoring portal for registered Emergency Contacts.
              </p>
              <ul class="mt-3.5 space-y-2 text-xs text-slate-300 border-t border-white/10 pt-3">
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">notifications_active</span>
                  <span><strong>Mobile Push & SMS:</strong> Instant phone vibration & banner alerts</span>
                </li>
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">map</span>
                  <span><strong>Dual-Source GPS Map:</strong> Hardware GPS + automatic Phone GPS fallback</span>
                </li>
                <li class="flex items-center gap-2">
                  <span class="material-icons text-sm text-[#00B85C]">emergency</span>
                  <span><strong>Two-Way SOS:</strong> One-tap distress alerts between rider & family</span>
                </li>
              </ul>
            </div>
          </div>
        </div>

        <!-- 4 Automated Safety Interlocks -->
        <div class="bg-[#0B2540]/80 border border-white/10 rounded-3xl p-6 sm:p-8 shadow-xl backdrop-blur-md">
          <h3 class="text-lg font-bold text-white flex items-center gap-2 mb-4">
            <span class="material-icons text-[#00B85C]">shield</span>
            <span>4 Automated Safety & Security Interlocks</span>
          </h3>

          <div class="grid grid-cols-1 sm:grid-cols-2 gap-4">
            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4 flex gap-3.5">
              <div class="w-10 h-10 rounded-xl bg-red-500/15 border border-red-400/30 flex items-center justify-center text-red-400 flex-shrink-0">
                <span class="material-icons">no_drinks</span>
              </div>
              <div>
                <h4 class="text-sm font-bold text-white">1. Anti-Drunk Driving Engine Lock</h4>
                <p class="text-xs text-slate-300 mt-1 leading-relaxed">
                  If the helmet's MQ-3 sensor detects alcohol above the safety threshold, the ignition relay immediately blocks or cuts off the engine and alerts emergency contacts via Push Notification and SMS.
                </p>
              </div>
            </div>

            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4 flex gap-3.5">
              <div class="w-10 h-10 rounded-xl bg-amber-500/15 border border-amber-400/30 flex items-center justify-center text-amber-400 flex-shrink-0">
                <span class="material-icons">Run_circle</span>
              </div>
              <div>
                <h4 class="text-sm font-bold text-white">2. Helmet-On Ignition Interlock</h4>
                <p class="text-xs text-slate-300 mt-1 leading-relaxed">
                  The motorcycle engine can only be started from the dashboard when both the Smart Helmet and Motorcycle modules are powered on and connected. Removing the helmet triggers an immediate safety warning.
                </p>
              </div>
            </div>

            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4 flex gap-3.5">
              <div class="w-10 h-10 rounded-xl bg-rose-500/15 border border-rose-400/30 flex items-center justify-center text-rose-400 flex-shrink-0">
                <span class="material-icons">car_crash</span>
              </div>
              <div>
                <h4 class="text-sm font-bold text-white">3. Automatic Crash Detection & Dispatch</h4>
                <p class="text-xs text-slate-300 mt-1 leading-relaxed">
                  When the MPU6050 gyroscope/accelerometer detects high G-force impact or extreme motorcycle tilt (>60° roll/pitch), VigiLERT cuts engine ignition, pins the exact GPS crash coordinates on the map, and dispatches emergency SMS + Mobile Push alerts.
                </p>
              </div>
            </div>

            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4 flex gap-3.5">
              <div class="w-10 h-10 rounded-xl bg-emerald-500/15 border border-emerald-400/30 flex items-center justify-center text-emerald-400 flex-shrink-0">
                <span class="material-icons">lock</span>
              </div>
              <div>
                <h4 class="text-sm font-bold text-white">4. Parked Anti-Theft Siren & Remote Silence</h4>
                <p class="text-xs text-slate-300 mt-1 leading-relaxed">
                  When the engine is turned off, the SW-420 vibration sensor arms automatically. Repeated tampering or movement triggers the 110dB police siren on the motorcycle and sends an Anti-Theft Push Alert with a remote "Mute Alarm" button.
                </p>
              </div>
            </div>
          </div>
        </div>

        <!-- Daily Riding Checklist -->
        <div class="bg-gradient-to-r from-[#0B2540] to-[#08304B] border border-[#00B85C]/30 rounded-3xl p-6 shadow-xl">
          <h3 class="text-base font-bold text-white flex items-center gap-2 mb-3">
            <span class="material-icons text-[#00B85C]">fact_check</span>
            <span>Daily Riding Routine (After Initial Setup)</span>
          </h3>
          <div class="grid grid-cols-1 sm:grid-cols-4 gap-3 text-xs">
            <div class="bg-[#061B2B]/70 rounded-xl p-3.5 border border-white/10">
              <span class="text-[#00B85C] font-black">STEP 1</span>
              <p class="font-bold text-white mt-1">Turn On Phone Hotspot</p>
              <p class="text-slate-300 mt-0.5">Enable your phone's 2.4 GHz mobile hotspot (the one saved during pairing).</p>
            </div>
            <div class="bg-[#061B2B]/70 rounded-xl p-3.5 border border-white/10">
              <span class="text-[#00B85C] font-black">STEP 2</span>
              <p class="font-bold text-white mt-1">Power On Both Modules</p>
              <p class="text-slate-300 mt-0.5">Switch on the Helmet Module and Motorcycle Base Unit. They auto-connect in ~5 seconds.</p>
            </div>
            <div class="bg-[#061B2B]/70 rounded-xl p-3.5 border border-white/10">
              <span class="text-[#00B85C] font-black">STEP 3</span>
              <p class="font-bold text-white mt-1">Wear Helmet & Start Engine</p>
              <p class="text-slate-300 mt-0.5">Put on your helmet (sobriety clear) and tap <strong>Start Engine</strong> on the Dashboard.</p>
            </div>
            <div class="bg-[#061B2B]/70 rounded-xl p-3.5 border border-white/10">
              <span class="text-[#00B85C] font-black">STEP 4</span>
              <p class="font-bold text-white mt-1">Ride with Live Telemetry</p>
              <p class="text-slate-300 mt-0.5">Your trip route, speed, and safety alerts sync live to your account and Emergency Contacts.</p>
            </div>
          </div>
        </div>
      </div>

      <!-- ======================================================================= -->
      <!-- TAB 2: BUYER INSTALLATION GUIDE (WHAT'S IN THE BOX & PHYSICAL WIRING)  -->
      <!-- ======================================================================= -->
      <div v-if="activeTab === 'installation'" class="space-y-6">

        <!-- What's in the Box -->
        <div class="bg-[#0B2540]/80 border border-white/10 rounded-3xl p-6 sm:p-8 shadow-xl backdrop-blur-md">
          <div class="flex flex-col md:flex-row md:items-center justify-between gap-4 pb-5 border-b border-white/10">
            <div>
              <span class="text-xs font-bold uppercase tracking-wider text-[#00B85C]">New Buyer Unboxing & Mounting</span>
              <h2 class="text-xl sm:text-2xl font-black text-white mt-1">
                What's Included in Your VigiLERT Hardware Kit
              </h2>
              <p class="text-xs sm:text-sm text-slate-300 mt-1">
                Before pairing your account, verify all components in your VigiLERT box and follow the 4-step physical installation below.
              </p>
            </div>
            <button
              @click="activeTab = 'pairing'"
              class="self-start md:self-center px-4 py-2.5 rounded-xl bg-[#00B85C] hover:bg-[#00c965] text-white text-xs font-bold transition-all flex items-center gap-1.5 whitespace-nowrap shadow-lg shadow-[#00B85C]/25"
            >
              <span>Proceed to Wireless Pairing</span>
              <span class="material-icons text-sm">wifi_tethering</span>
            </button>
          </div>

          <div class="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-4 gap-3.5 mt-5">
            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4">
              <span class="material-icons text-[#00B85C] text-2xl">two_wheeler</span>
              <p class="font-bold text-white text-sm mt-2">1. Motorcycle Base Box</p>
              <p class="text-xs text-slate-300 mt-1">ESP32 controller, MPU6050 crash sensor, SW-420 vibration sensor, ignition relay & 110dB siren.</p>
            </div>
            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4">
              <span class="material-icons text-blue-400 text-2xl">sports_motorsports</span>
              <p class="font-bold text-white text-sm mt-2">2. Smart Helmet Unit</p>
              <p class="text-xs text-slate-300 mt-1">Compact wireless ESP32 module with MQ-3 breath alcohol sensor & rechargeable battery.</p>
            </div>
            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4">
              <span class="material-icons text-amber-400 text-2xl">satellite_alt</span>
              <p class="font-bold text-white text-sm mt-2">3. GPS Antenna & GSM Slot</p>
              <p class="text-xs text-slate-300 mt-1">External active ceramic NEO-6M GPS antenna + SIM800L Micro/Nano SIM card slot.</p>
            </div>
            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4">
              <span class="material-icons text-purple-400 text-2xl">cable</span>
              <p class="font-bold text-white text-sm mt-2">4. Ignition & Power Harness</p>
              <p class="text-xs text-slate-300 mt-1">12V-to-5V buck converter power cable + 2-wire ignition key switch relay connector.</p>
            </div>
          </div>
        </div>

        <!-- Step-by-Step Hardware Installation Guide -->
        <div class="bg-[#0B2540]/80 border border-white/10 rounded-3xl p-6 sm:p-8 shadow-xl backdrop-blur-md">
          <h3 class="text-lg font-bold text-white flex items-center gap-2 mb-5">
            <span class="material-icons text-[#00B85C]">handyman</span>
            <span>Physical Hardware Installation (4 Easy Steps)</span>
          </h3>

          <div class="space-y-4">
            <!-- Install Step 1 -->
            <div class="bg-[#061B2B]/85 border border-white/10 rounded-2xl p-5 flex flex-col sm:flex-row gap-4">
              <div class="w-10 h-10 rounded-xl bg-[#00B85C] text-white font-black text-base flex items-center justify-center flex-shrink-0 shadow-md">
                1
              </div>
              <div class="flex-1">
                <div class="flex flex-wrap items-center justify-between gap-2">
                  <h4 class="text-base font-bold text-white">Insert Active SIM Card & Place GPS Antenna</h4>
                  <span class="text-[11px] font-semibold px-2.5 py-0.5 rounded-full bg-amber-500/15 text-amber-300 border border-amber-400/30">
                    Before Mounting
                  </span>
                </div>
                <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                  Insert an active 2G/GSM-compatible SIM card (with SMS load and PIN lock disabled) into the <strong>SIM800L slot</strong> inside the Motorcycle Base Unit. Route the <strong>NEO-6M ceramic GPS antenna</strong> under the front plastic cowl or speedometer cover with the ceramic face pointing upward toward the sky (never buried underneath a metal fuel tank).
                </p>
              </div>
            </div>

            <!-- Install Step 2 -->
            <div class="bg-[#061B2B]/85 border border-white/10 rounded-2xl p-5 flex flex-col sm:flex-row gap-4">
              <div class="w-10 h-10 rounded-xl bg-[#00B85C] text-white font-black text-base flex items-center justify-center flex-shrink-0 shadow-md">
                2
              </div>
              <div class="flex-1">
                <div class="flex flex-wrap items-center justify-between gap-2">
                  <h4 class="text-base font-bold text-white">Mount the Motorcycle Base Unit Level Under the Seat</h4>
                  <span class="text-[11px] font-semibold px-2.5 py-0.5 rounded-full bg-blue-500/15 text-blue-300 border border-blue-400/30">
                    MPU6050 Calibration
                  </span>
                </div>
                <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                  Secure the Motorcycle Base Unit flat and level inside the under-seat compartment or fairing using the included dual-lock adhesive pads or zip ties. Keeping the box flat while the bike is upright ensures the <strong>MPU6050 accelerometer/gyroscope</strong> accurately measures 0° lean angle and avoids false tilt alarms.
                </p>
              </div>
            </div>

            <!-- Install Step 3 -->
            <div class="bg-[#061B2B]/85 border border-white/10 rounded-2xl p-5 flex flex-col sm:flex-row gap-4">
              <div class="w-10 h-10 rounded-xl bg-[#00B85C] text-white font-black text-base flex items-center justify-center flex-shrink-0 shadow-md">
                3
              </div>
              <div class="flex-1">
                <div class="flex flex-wrap items-center justify-between gap-2">
                  <h4 class="text-base font-bold text-white">Connect 12V Power & Ignition Key Switch Relay</h4>
                  <span class="text-[11px] font-semibold px-2.5 py-0.5 rounded-full bg-emerald-500/15 text-emerald-300 border border-emerald-400/30">
                    Engine Interlock
                  </span>
                </div>
                <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                  Connect the red/black 12V-to-5V power leads to the motorcycle battery terminals. Connect the two relay harness wires (<strong>COM</strong> and <strong>NO</strong> on the GPIO 13 relay module) inline with your motorcycle's ignition key switch wire. This allows VigiLERT to remotely enable or cut engine ignition when you tap <strong>Start / Stop Engine</strong> or when alcohol/crash is detected.
                </p>
              </div>
            </div>

            <!-- Install Step 4 -->
            <div class="bg-[#061B2B]/85 border border-white/10 rounded-2xl p-5 flex flex-col sm:flex-row gap-4">
              <div class="w-10 h-10 rounded-xl bg-[#00B85C] text-white font-black text-base flex items-center justify-center flex-shrink-0 shadow-md">
                4
              </div>
              <div class="flex-1">
                <div class="flex flex-wrap items-center justify-between gap-2">
                  <h4 class="text-base font-bold text-white">Clip the Smart Helmet Module Inside Your Helmet</h4>
                  <span class="text-[11px] font-semibold px-2.5 py-0.5 rounded-full bg-purple-500/15 text-purple-300 border border-purple-400/30">
                    Helmet Unit
                  </span>
                </div>
                <p class="text-xs text-slate-300 mt-1.5 leading-relaxed">
                  Attach the Smart Helmet Module inside the inner padding of your helmet so the <strong>MQ-3 alcohol sensor</strong> sits near the front chin bar and the wear sensor rests against the inner liner. Charge the helmet battery via USB-C before your first ride.
                </p>
              </div>
            </div>
          </div>

          <div class="mt-6 pt-5 border-t border-white/10 flex flex-col sm:flex-row items-center justify-between gap-4">
            <p class="text-xs text-slate-300">
              Finished installing your hardware kit? Next, link both modules to your VigiLERT account and Wi-Fi hotspot.
            </p>
            <button
              @click="activeTab = 'pairing'"
              class="w-full sm:w-auto px-5 py-3 rounded-xl bg-gradient-to-r from-[#00B85C] to-[#087A45] hover:from-[#00c965] hover:to-[#0a8c4f] text-white text-xs sm:text-sm font-bold shadow-lg shadow-[#00B85C]/25 transition-all flex items-center justify-center gap-2"
            >
              <span class="material-icons text-base">wifi_tethering</span>
              <span>Go to Step 3: Wireless Device Pairing</span>
            </button>
          </div>
        </div>
      </div>

      <!-- ======================================================================= -->
      <!-- TAB 3: WIRELESS DEVICE PAIRING & LIVE DIAGNOSTICS                      -->
      <!-- ======================================================================= -->
      <div v-if="activeTab === 'pairing'" class="space-y-6">

        <!-- ===== 1. YOUR ACCOUNT PAIRING KEY (FIREBASE UID) ===== -->
        <div class="bg-[#0B2540]/80 rounded-3xl shadow-xl p-6 sm:p-7 border border-white/10 backdrop-blur-md">
          <div class="flex flex-col sm:flex-row sm:items-center justify-between gap-2 mb-3">
            <div>
              <h2 class="text-base sm:text-lg font-bold text-white flex items-center gap-2">
                <span class="material-icons text-xl text-[#00B85C]">vpn_key</span>
                <span>Step 1: Copy Your Account Pairing Key (User UID)</span>
              </h2>
              <p class="text-xs text-slate-300 mt-0.5">
                This unique key links your physical Helmet and Motorcycle ESP32 modules directly to your VigiLERT account.
              </p>
            </div>
            <span class="self-start sm:self-center text-[11px] font-bold px-2.5 py-1 rounded-full bg-[#00B85C]/15 text-[#00B85C] border border-[#00B85C]/30">
              Required Once During Setup
            </span>
          </div>

          <div
            @click="copyUID"
            class="flex items-center gap-3 bg-[#061B2B] border-2 border-emerald-500/30 rounded-2xl px-4 py-3.5 cursor-pointer hover:border-[#00B85C] active:scale-98 transition-all select-all group"
            title="Tap to copy your Pairing Key"
          >
            <span class="material-icons text-[#00B85C] text-xl">fingerprint</span>
            <span class="font-mono text-sm text-emerald-300 break-all flex-1">{{ authStore.user?.uid ?? 'Not logged in' }}</span>
            <span class="px-3 py-1.5 rounded-xl bg-[#00B85C]/15 border border-[#00B85C]/30 text-xs font-bold text-[#00B85C] group-hover:bg-[#00B85C] group-hover:text-white transition-all flex items-center gap-1.5">
              <span class="material-icons text-sm">{{ copied ? 'check_circle' : 'content_copy' }}</span>
              <span>{{ copied ? 'Copied!' : 'Copy Key' }}</span>
            </span>
          </div>

          <div v-if="copied" class="mt-2.5 flex items-center gap-1.5 text-[#00B85C] text-xs font-semibold">
            <span class="material-icons text-sm">check</span>
            <span>Pairing Key copied to clipboard! Paste this into the module setup page at 192.168.4.1.</span>
          </div>
        </div>

        <!-- ===== 2. LIVE CONNECTED DEVICES MONITOR ===== -->
        <div class="bg-[#0B2540]/80 rounded-3xl shadow-xl p-6 sm:p-7 border border-white/10 backdrop-blur-md">
          <div class="flex items-center justify-between mb-4">
            <div>
              <h2 class="text-base sm:text-lg font-bold text-white flex items-center gap-2">
                <span class="material-icons text-xl text-[#00B85C]">devices</span>
                <span>Live Hardware Connection Monitor</span>
                <span v-if="devices.length > 0"
                  class="bg-[#00B85C] text-white text-xs px-2.5 py-0.5 rounded-full font-bold shadow-sm">
                  {{ devices.filter(d => d.online).length }} / {{ devices.length }} Online
                </span>
              </h2>
              <p class="text-xs text-slate-300 mt-0.5">
                Real-time heartbeat check from your paired ESP32 modules in Firebase Realtime Database.
              </p>
            </div>
            <button @click="loadDevices" class="text-slate-300 hover:text-white transition-colors p-2 rounded-xl bg-white/5 border border-white/10" title="Refresh Heartbeat">
              <span class="material-icons text-xl" :class="{ 'animate-spin': loadingDevices }">refresh</span>
            </button>
          </div>

          <!-- Loading -->
          <div v-if="loadingDevices" class="flex items-center justify-center py-8 text-slate-400">
            <span class="material-icons animate-spin mr-2 text-[#00B85C]">sync</span>
            <span class="text-sm">Checking module heartbeats...</span>
          </div>

          <!-- No devices yet -->
          <div v-else-if="devices.length === 0" class="text-center py-8 bg-[#061B2B]/50 rounded-2xl border border-white/10">
            <div class="w-16 h-16 bg-white/5 rounded-full flex items-center justify-center mx-auto mb-3">
              <span class="material-icons text-3xl text-slate-500">devices_other</span>
            </div>
            <p class="font-bold text-white text-sm">No hardware modules paired yet</p>
            <p class="text-slate-400 text-xs mt-1 max-w-md mx-auto">
              Follow the 5-step Wireless Provisioning Guide below to connect your Motorcycle and Helmet modules to your Wi-Fi hotspot and account.
            </p>
            <div class="mt-4 flex items-center justify-center gap-2 text-xs text-[#00B85C] font-semibold">
              <span class="material-icons text-sm animate-pulse">wifi_tethering</span>
              <span>Listening for module heartbeats...</span>
            </div>
          </div>

          <!-- Device list -->
          <ul v-else class="grid grid-cols-1 sm:grid-cols-2 gap-3.5">
            <li v-for="device in devices" :key="device.key"
              class="flex items-center gap-4 p-4 rounded-2xl bg-[#061B2B]/80 border border-white/10 hover:border-[#00B85C]/30 transition-colors">
              <div :class="['w-12 h-12 rounded-2xl flex items-center justify-center flex-shrink-0 shadow-sm border',
                            device.online ? 'bg-[#00B85C]/15 border-[#00B85C]/40 text-[#00B85C]' : 'bg-white/5 border-white/10 text-slate-500']">
                <span class="material-icons text-2xl">
                  {{ device.key === 'motorcycle' ? 'two_wheeler' : 'sports_motorsports' }}
                </span>
              </div>
              <div class="flex-1 min-w-0">
                <p class="font-bold text-white text-sm capitalize">{{ device.key }} Module</p>
                <div class="flex flex-wrap items-center gap-2 mt-1">
                  <span :class="['inline-flex items-center gap-1 text-xs font-semibold px-2.5 py-0.5 rounded-full border',
                                 device.online ? 'bg-[#00B85C]/15 text-[#00B85C] border-[#00B85C]/30' : 'bg-white/5 text-slate-400 border-white/10']">
                    <span class="w-1.5 h-1.5 rounded-full" :class="device.online ? 'bg-[#00B85C] animate-pulse' : 'bg-slate-500'"></span>
                    {{ device.online ? 'Online' : 'Offline' }}
                  </span>
                  <span class="text-xs text-slate-400">Last seen: {{ device.lastSeen }}</span>
                </div>
              </div>
              <button @click="removeDevice(device.key)"
                class="text-red-400 hover:text-white hover:bg-red-500/20 transition-colors flex-shrink-0 p-2 rounded-xl border border-red-500/20"
                title="Unlink module from account">
                <span class="material-icons text-lg">delete_outline</span>
              </button>
            </li>
          </ul>

          <!-- Both devices connected — success state -->
          <div v-if="devices.length >= 2 && devices.every(d => d.online)"
            class="mt-4 bg-[#00B85C]/15 border border-[#00B85C]/30 rounded-2xl p-4 flex items-center gap-3">
            <span class="material-icons text-[#00B85C] text-2xl">verified</span>
            <div>
              <p class="font-bold text-white text-sm">All Modules Paired & Active!</p>
              <p class="text-emerald-300 text-xs mt-0.5">Your VigiLERT safety and anti-theft system is fully armed and streaming live telemetry.</p>
            </div>
          </div>
        </div>

        <!-- ===== 3. STEP-BY-STEP WIRELESS PAIRING GUIDE ===== -->
        <div class="bg-[#0B2540]/80 rounded-3xl shadow-xl p-6 sm:p-7 border border-white/10 backdrop-blur-md">
          <h2 class="text-base sm:text-lg font-bold text-white mb-5 flex items-center gap-2">
            <span class="material-icons text-xl text-[#00B85C]">list_alt</span>
            <span>Step 2: Wireless Hotspot Pairing Procedure</span>
          </h2>

          <ol class="relative border-l-2 border-[#00B85C]/30 ml-3 space-y-6">
            <li v-for="(step, i) in setupSteps" :key="i" class="ml-6">
              <div class="absolute -left-3.5 flex items-center justify-center w-7 h-7 rounded-full bg-gradient-to-br from-[#00B85C] to-[#087A45] text-white font-bold text-xs shadow-md shadow-[#00B85C]/20">
                {{ i + 1 }}
              </div>
              <p class="font-bold text-white text-sm">{{ step.title }}</p>
              <p class="text-slate-300 text-xs mt-1 leading-relaxed">{{ step.detail }}</p>
              <div v-if="step.code" class="mt-2 bg-[#061B2B] border border-white/10 rounded-lg px-3 py-2 inline-flex items-center gap-2">
                <span class="font-mono text-[#00B85C] text-xs font-bold">{{ step.code }}</span>
              </div>
              <div v-if="step.image" class="mt-2 bg-blue-500/10 border border-blue-400/20 rounded-xl p-3 flex items-center gap-2">
                <span class="material-icons text-blue-400 text-lg">{{ step.image }}</span>
                <span class="text-blue-300 text-xs">{{ step.imageLabel }}</span>
              </div>
            </li>
          </ol>

          <div class="mt-6 bg-amber-500/10 border border-amber-400/20 rounded-2xl p-4 flex gap-3">
            <span class="material-icons text-amber-400 flex-shrink-0">wifi_off</span>
            <p class="text-amber-200 text-xs leading-relaxed">
              <strong>Tip for Riders:</strong> Because your motorcycle travels on the road away from home Wi-Fi, we recommend entering your <strong>Smartphone Mobile Hotspot SSID & Password (set to 2.4 GHz band)</strong> during Step 4 so your modules automatically connect whenever your phone hotspot is turned on.
            </p>
          </div>
        </div>

        <!-- ===== 4. TROUBLESHOOTING & CHANGING WI-FI (COLLAPSIBLE ADVANCED RESET) ===== -->
        <div class="bg-[#0B2540]/80 rounded-3xl shadow-xl p-6 border border-white/10 backdrop-blur-md">
          <button
            @click="showAdvancedReset = !showAdvancedReset"
            class="w-full flex items-center justify-between text-left"
          >
            <div class="flex items-center gap-2.5">
              <span class="material-icons text-amber-400 text-xl">help_outline</span>
              <div>
                <h2 class="text-sm sm:text-base font-bold text-white">Need to Change Wi-Fi Hotspot or Transfer Ownership?</h2>
                <p class="text-xs text-slate-400">How to re-enter pairing mode or perform a factory NVS reset</p>
              </div>
            </div>
            <span class="material-icons text-slate-400 transition-transform" :class="{ 'rotate-180': showAdvancedReset }">
              expand_more
            </span>
          </button>

          <div v-if="showAdvancedReset" class="mt-4 pt-4 border-t border-white/10 space-y-4 text-xs text-slate-300">
            <div class="bg-[#061B2B]/80 border border-white/10 rounded-2xl p-4 space-y-2">
              <p class="font-bold text-white flex items-center gap-1.5">
                <span class="material-icons text-sm text-[#00B85C]">wifi_find</span>
                <span>Option A: Automatic Fallback Hotspot (No Computer Needed)</span>
              </p>
              <p class="leading-relaxed">
                If your saved Wi-Fi / Phone Hotspot is turned off when the module powers on, the ESP32 waits 20 seconds and automatically re-opens its <strong>VIGILERT-SETUP-XXXX</strong> configuration hotspot so you can connect to <code class="text-[#00B85C]">http://192.168.4.1</code> and enter a new Wi-Fi network or new User UID.
              </p>
            </div>

            <div class="bg-[#061B2B]/80 border border-red-500/20 rounded-2xl p-4 space-y-2">
              <p class="font-bold text-red-300 flex items-center gap-1.5">
                <span class="material-icons text-sm text-red-400">restart_alt</span>
                <span>Option B: Technician USB Factory Reset (Serial Command)</span>
              </p>
              <p class="leading-relaxed text-slate-400">
                To wipe saved credentials via USB cable, open the Arduino Serial Monitor at 115200 baud and send:
              </p>
              <div class="bg-[#0B2540] border border-white/10 rounded-xl px-4 py-2.5 flex items-center gap-3">
                <span class="font-mono text-[#00B85C] text-sm flex-1 font-bold">RESET DEVICE</span>
                <button @click="copyResetCmd" class="text-slate-300 hover:text-white transition-colors px-2.5 py-1 rounded-lg bg-white/5 text-xs font-semibold flex items-center gap-1" title="Copy command">
                  <span class="material-icons text-sm">{{ resetCopied ? 'check' : 'content_copy' }}</span>
                  <span>{{ resetCopied ? 'Copied' : 'Copy' }}</span>
                </button>
              </div>
            </div>
          </div>
        </div>

      </div>

      <!-- ===== ONBOARDING FOOTER CTA ===== -->
      <div v-if="isOnboarding" class="pb-4">
        <button @click="goToDashboard"
          class="w-full py-4 rounded-2xl font-bold text-base transition-all duration-300 shadow-lg shadow-[#00B85C]/25 flex items-center justify-center gap-3 bg-gradient-to-r from-[#00B85C] to-[#087A45] hover:from-[#00c965] hover:to-[#0a8c4f] text-white">
          <span class="material-icons text-xl">{{ devices.length > 0 ? 'dashboard' : 'skip_next' }}</span>
          {{ devices.length > 0 ? 'Continue to Rider Dashboard' : 'Skip for now — Go to Rider Dashboard' }}
        </button>
      </div>

    </div>
  </div>
</template>

<script setup>
import { ref, computed, onMounted, onUnmounted } from 'vue'
import { useRouter, useRoute } from 'vue-router'
import { useAuthStore } from '../stores/auth'
import { database } from '../firebase/config'
import { ref as dbRef, onValue, remove } from 'firebase/database'

const router = useRouter()
const route = useRoute()
const authStore = useAuthStore()

// Tabs state
const tabs = [
  { id: 'how-it-works', label: '1. How VigiLERT Works', icon: 'auto_awesome' },
  { id: 'installation', label: '2. Buyer Installation Guide', icon: 'handyman' },
  { id: 'pairing', label: '3. Wireless Device Pairing', icon: 'wifi_tethering' }
]
const activeTab = ref('how-it-works')

// State
const copied = ref(false)
const resetCopied = ref(false)
const showAdvancedReset = ref(false)
const devices = ref([])
const loadingDevices = ref(true)

// Are we in onboarding mode? (came from register)
const isOnboarding = computed(() => route.query.onboarding === 'true')

// Setup steps
const setupSteps = [
  {
    title: 'Power on your VigiLERT module',
    detail: 'Turn on your Motorcycle Ignition (to power the Motorcycle Base Unit) or switch on the Smart Helmet Module. When unconfigured, the status LED blinks slowly.',
    code: null,
    image: null,
  },
  {
    title: 'Connect to the module Wi-Fi hotspot',
    detail: 'On your smartphone, open Wi-Fi Settings and connect to the network named VIGILERT-SETUP-XXXX (where XXXX is the module ID).',
    code: 'SSID: VIGILERT-SETUP-XXXX',
    image: 'wifi_tethering',
    imageLabel: '"No Internet" notice is normal during local setup',
  },
  {
    title: 'Open the configuration portal (192.168.4.1)',
    detail: 'If the captive portal page does not pop up automatically, open your mobile browser and navigate to:',
    code: 'http://192.168.4.1',
    image: null,
  },
  {
    title: 'Enter your Phone Hotspot Wi-Fi & Account Pairing Key',
    detail: 'Enter your 2.4 GHz Phone Mobile Hotspot (or Home Wi-Fi) SSID and password, then paste your Account Pairing Key (UID) copied from Step 1 above. Tap Save & Connect.',
    code: null,
    image: 'vpn_key',
    imageLabel: 'Requires 2.4 GHz Wi-Fi / Mobile Hotspot band',
  },
  {
    title: 'Verify live connection above',
    detail: 'The ESP32 saves your credentials to flash memory, reboots, and connects to Firebase. Within 10–15 seconds, it will appear as "Online" in the Live Hardware Connection Monitor above.',
    code: null,
    image: 'check_circle',
    imageLabel: 'Repeat once for the Motorcycle Unit and once for the Helmet Unit',
  },
]

// Helper to check if a specific device ('helmet' or 'motorcycle') is online
function isDeviceOnline(key) {
  const found = devices.value.find(d => d.key === key)
  return Boolean(found && found.online)
}

// Copy user UID
function copyUID() {
  if (!authStore.user?.uid) return
  navigator.clipboard.writeText(authStore.user.uid).then(() => {
    copied.value = true
    setTimeout(() => { copied.value = false }, 3000)
  })
}

// Copy reset command
function copyResetCmd() {
  navigator.clipboard.writeText('RESET DEVICE').then(() => {
    resetCopied.value = true
    setTimeout(() => { resetCopied.value = false }, 2500)
  })
}

// Track local packet arrival timestamps per device so NTP clock skew or timestamp=0 never causes false Offline status
const localDeviceSeenAt = ref({ helmet: 0, motorcycle: 0 })
let initialDevicesSnapDone = false
let prevLiveMpuSig = ''
let liveTelemetryUnsub = null
let alcoholTelemetryUnsub = null

// Format timestamp to "X ago" or time string
function formatLastSeen(ts, key) {
  const localSeen = localDeviceSeenAt.value[key] || 0
  const effectiveTs = localSeen > 0 ? localSeen : Number(ts || 0)
  if (!effectiveTs) return 'Never'
  const diffSec = Math.max(0, Math.floor((Date.now() - effectiveTs) / 1000))
  if (diffSec < 15) return 'Just now (Live)'
  if (diffSec < 60) return `${diffSec}s ago`
  if (diffSec < 3600) return `${Math.floor(diffSec / 60)}m ago`
  return `${Math.floor(diffSec / 3600)}h ago`
}

// Is the device considered "online" (active stream within 30s or fresh timestamp)?
function isOnline(ts, status, key) {
  if (status && status !== 'On') return false
  const localSeen = localDeviceSeenAt.value[key] || 0
  if (localSeen > 0 && Date.now() - localSeen <= 30000) return true
  if (!ts || Number(ts) < 1700000000000) return false
  return Math.abs(Date.now() - Number(ts)) < 25000
}

let devicesUnsub = null

function rebuildDevicesList(val) {
  if (!val) {
    devices.value = []
    return
  }
  const list = []
  for (const [key, dev] of Object.entries(val)) {
    const hb = dev.timestamp || dev.lastHeartbeat || dev.uptime || 0
    list.push({
      key, // 'motorcycle' | 'helmet'
      online: isOnline(hb, dev.status, key),
      lastSeen: formatLastSeen(hb, key),
      timestamp: hb,
    })
  }
  devices.value = list
}

let latestDevicesSnapshotVal = null

function loadDevices() {
  const uid = authStore.user?.uid
  if (!uid) {
    loadingDevices.value = false
    return
  }
  loadingDevices.value = true
  initialDevicesSnapDone = false

  const devicesRef = dbRef(database, `helmet_public/${uid}/devices`)
  devicesUnsub = onValue(devicesRef, (snapshot) => {
    loadingDevices.value = false
    const val = snapshot.val()
    latestDevicesSnapshotVal = val
    if (initialDevicesSnapDone && val) {
      for (const [key, dev] of Object.entries(val)) {
        if (dev && dev.status === 'On') {
          localDeviceSeenAt.value[key] = Date.now()
        }
      }
    }
    initialDevicesSnapDone = true
    rebuildDevicesList(val)
  }, (err) => {
    console.error('Error loading devices:', err)
    loadingDevices.value = false
  })

  // Also cross-verify Motorcycle via live MPU6050 telemetry stream (ONLY when real MPU6050 values change after initial load)
  let initLive = false
  liveTelemetryUnsub = onValue(dbRef(database, `helmet_public/${uid}/live`), (snap) => {
    const live = snap.val()
    if (!live) return
    const sig = live.mpu6050 ? `${live.mpu6050.accelX}_${live.mpu6050.accelY}_${live.mpu6050.roll}` : ''
    if (initLive && sig && sig !== prevLiveMpuSig) {
      localDeviceSeenAt.value.motorcycle = Date.now()
      if (latestDevicesSnapshotVal) rebuildDevicesList(latestDevicesSnapshotVal)
    }
    if (sig) prevLiveMpuSig = sig
    initLive = true
  })

  // Also cross-verify Helmet via live MQ-3 alcohol sensor stream
  let initAlc = false
  alcoholTelemetryUnsub = onValue(dbRef(database, `helmet_public/${uid}/alcohol/status`), (snap) => {
    if (!snap.val()) return
    if (initAlc) {
      localDeviceSeenAt.value.helmet = Date.now()
      if (latestDevicesSnapshotVal) rebuildDevicesList(latestDevicesSnapshotVal)
    }
    initAlc = true
  })
}

function removeDevice(key) {
  const uid = authStore.user?.uid
  if (!uid) return
  if (!confirm(`Are you sure you want to unlink the ${key} module from your account?`)) return

  const devRef = dbRef(database, `helmet_public/${uid}/devices/${key}`)
  remove(devRef).catch((err) => console.error('Error removing device:', err))
}

function goToDashboard() {
  router.push('/dashboard')
}

onMounted(() => {
  if (route.query.tab && ['how-it-works', 'installation', 'pairing'].includes(route.query.tab)) {
    activeTab.value = route.query.tab
  }
  loadDevices()
})

onUnmounted(() => {
  if (devicesUnsub) devicesUnsub()
  if (liveTelemetryUnsub) liveTelemetryUnsub()
  if (alcoholTelemetryUnsub) alcoholTelemetryUnsub()
})
</script>
