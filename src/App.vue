<template>
  <div class="min-h-screen flex flex-col bg-[#061B2B] text-white selection:bg-[#00B85C] selection:text-white font-['Inter',sans-serif] relative overflow-x-hidden">
    
    <!-- Global Futuristic Ambient Glow & Faint Cyber Grid -->
    <div class="fixed inset-0 pointer-events-none z-0 overflow-hidden">
      <!-- Dark Blue Center Radial Gradient -->
      <div class="absolute inset-0 bg-[radial-gradient(circle_at_50%_20%,#0B2540_0%,#061B2B_80%)]"></div>
      
      <!-- Faint Cyber Grid Pattern -->
      <div class="absolute inset-0 opacity-[0.03]"
        style="background-image: linear-gradient(rgba(112,227,74,0.3) 1px, transparent 1px), linear-gradient(90deg, rgba(112,227,74,0.3) 1px, transparent 1px); background-size: 48px 48px;">
      </div>

      <!-- Subtle Ambient Emerald Glows -->
      <div class="absolute -top-32 -left-32 w-96 h-96 bg-[#00B85C]/10 rounded-full blur-3xl pointer-events-none"></div>
      <div class="absolute top-1/2 -right-32 w-96 h-96 bg-[#00B85C]/5 rounded-full blur-3xl pointer-events-none"></div>
    </div>

    <!-- Top Navigation Header (Authenticated) -->
    <header v-if="authStore.isAuthenticated" class="sticky top-0 z-50 bg-[#0B2540]/85 backdrop-blur-md border-b border-white/10 shadow-xl transition-all duration-300">
      <div class="max-w-7xl mx-auto px-4 sm:px-6 lg:px-8">
        <div class="flex justify-between h-16 sm:h-20 items-center">
          
          <!-- Left: Branding & Tagline -->
          <div class="flex items-center gap-3 sm:gap-6">
            <router-link to="/dashboard" class="flex items-center gap-2.5 sm:gap-3 group focus:outline-none">
              <!-- Shield Logo -->
              <div class="w-10 h-10 sm:w-11 sm:h-11 relative flex items-center justify-center">
                <img 
                  src="/vigilert-logo.png" 
                  alt="VigiLERT Logo" 
                  class="w-full h-full object-contain filter drop-shadow-[0_0_8px_rgba(0,184,92,0.5)] group-hover:scale-105 transition-transform" 
                />
              </div>
              
              <!-- Brand Title + ECG Wave -->
              <div class="flex flex-col">
                <div class="flex items-center gap-1.5">
                  <span class="text-xl sm:text-2xl font-black tracking-tight text-white">
                    Vigi<span class="text-[#00B85C]">LERT</span>
                  </span>
                  <svg class="h-4 sm:h-5 w-10 sm:w-14 text-[#00B85C] inline-block" viewBox="0 0 80 28" fill="none">
                    <path d="M0 14 H22 L28 3 L34 25 L40 8 L46 19 L52 14 H80" stroke="currentColor" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/>
                  </svg>
                </div>
                <span class="hidden sm:inline-block text-[11px] font-medium italic text-slate-300 tracking-wider">
                  Ride Smart. Stay Safe.
                </span>
              </div>
            </router-link>

            <!-- Desktop Navigation Pills -->
            <nav class="hidden md:flex items-center gap-1.5 lg:gap-2 ml-4 lg:ml-8">
              <router-link to="/dashboard" class="app-nav-pill" prefetch>
                <svg class="w-4 h-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                  <rect width="7" height="9" x="3" y="3" rx="1"/>
                  <rect width="7" height="5" x="14" y="3" rx="1"/>
                  <rect width="7" height="9" x="14" y="12" rx="1"/>
                  <rect width="7" height="5" x="3" y="16" rx="1"/>
                </svg>
                <span>Dashboard</span>
              </router-link>

              <router-link to="/emergency-contacts" class="app-nav-pill" prefetch>
                <svg class="w-4 h-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                  <path d="M16 21v-2a4 4 0 0 0-4-4H6a4 4 0 0 0-4 4v2"/>
                  <circle cx="9" cy="7" r="4"/>
                  <path d="M22 21v-2a4 4 0 0 0-3-3.87"/>
                  <path d="M16 3.13a4 4 0 0 1 0 7.75"/>
                </svg>
                <span>Emergency Contacts</span>
              </router-link>

              <router-link to="/trip-history" class="app-nav-pill" prefetch>
                <svg class="w-4 h-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                  <circle cx="12" cy="12" r="10"/>
                  <polyline points="12 6 12 12 16 14"/>
                </svg>
                <span>Trip History</span>
              </router-link>

              <router-link to="/device-setup" class="app-nav-pill" prefetch>
                <svg class="w-4 h-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                  <rect width="14" height="20" x="5" y="2" rx="2" ry="2"/>
                  <path d="M12 18h.01"/>
                </svg>
                <span>Device Setup</span>
              </router-link>

              <router-link to="/profile" class="app-nav-pill" prefetch>
                <svg class="w-4 h-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                  <path d="M19 21v-2a4 4 0 0 0-4-4H9a4 4 0 0 0-4 4v2"/>
                  <circle cx="12" cy="7" r="4"/>
                </svg>
                <span>Profile</span>
              </router-link>
            </nav>
          </div>

          <!-- Right: User Profile & Actions -->
          <div class="flex items-center gap-2.5 sm:gap-3">

            <!-- Desktop Engine Start/Stop Quick Button (Since Dashboard Card was removed) -->
            <button
              type="button"
              @click="handleNavEngineToggle"
              :disabled="navEnginePending"
              :class="[
                'hidden sm:inline-flex items-center gap-2 px-4 py-2 rounded-xl text-xs font-extrabold transition-all duration-300 border shadow-lg',
                navBotAnim === 'start' ? 'scale-105' : navBotAnim === 'stop' ? 'scale-95' : '',
                navEnginePending
                  ? 'bg-amber-500/20 border-amber-400/50 text-amber-300 cursor-wait'
                  : navEngineRunning
                    ? 'bg-gradient-to-r from-red-600 to-rose-700 hover:from-red-500 hover:to-rose-600 border-red-300/50 text-white shadow-red-500/30 animate-pulse'
                    : (navAlcoholDetected || !navHelmetPaired || !navMotorcyclePaired)
                      ? 'bg-[#061B2B]/80 border-white/15 text-slate-400 hover:border-white/30'
                      : 'bg-gradient-to-r from-[#00B85C] to-[#087A45] hover:from-[#00c965] hover:to-[#0a8c4f] border-emerald-300/40 text-white shadow-[#00B85C]/30'
              ]"
              :title="navEngineRunning ? 'Stop Motorcycle Engine' : 'Start Motorcycle Engine'"
            >
              <span :class="['material-icons text-base', navEnginePending ? 'animate-spin' : (navBotAnim ? 'nav-icon-spin' : '')]">
                {{ navEnginePending ? 'refresh' : 'power_settings_new' }}
              </span>
              <span>{{ navEnginePending ? (navEngineRunning ? 'Stopping...' : 'Starting...') : (navEngineRunning ? 'Stop Engine' : 'Start Engine') }}</span>
            </button>
            
            <!-- User Profile Chip (Desktop) -->
            <router-link 
              to="/profile" 
              class="hidden sm:flex items-center gap-3 bg-[#061B2B]/60 hover:bg-[#061B2B]/90 border border-white/10 hover:border-[#00B85C]/50 rounded-2xl py-1.5 px-3.5 backdrop-blur-sm transition-all group cursor-pointer"
              title="View & Edit Profile Settings"
            >
              <!-- Avatar -->
              <div class="relative w-8 h-8 rounded-full overflow-hidden border border-emerald-400/40 group-hover:border-[#00B85C] bg-gradient-to-tr from-[#00B85C] to-[#0B2540] flex items-center justify-center flex-shrink-0 transition-all">
                <img 
                  v-if="authStore.photoURL" 
                  :src="authStore.photoURL" 
                  alt="User Avatar"
                  class="w-full h-full object-cover" 
                />
                <span v-else class="text-xs font-bold text-white">
                  {{ (authStore.user?.displayName || authStore.user?.email || 'R')[0].toUpperCase() }}
                </span>
                <span class="absolute bottom-0 right-0 w-2 h-2 rounded-full bg-[#00B85C] ring-1 ring-[#061B2B]"></span>
              </div>

              <!-- Name & Role -->
              <div class="flex flex-col text-left">
                <span class="text-xs font-bold text-white max-w-[120px] truncate leading-tight group-hover:text-[#00B85C] transition-colors">
                  {{ authStore.user?.displayName || authStore.user?.email?.split('@')[0] || 'Rider' }}
                </span>
                <div class="flex items-center gap-1 mt-0.5">
                  <span class="w-1.5 h-1.5 rounded-full bg-[#00B85C] animate-pulse"></span>
                  <span class="text-[10px] text-slate-300 font-medium uppercase tracking-wider">Rider Settings</span>
                </div>
              </div>
            </router-link>

            <!-- Logout Button (Desktop) -->
            <button 
              @click="handleLogout" 
              class="hidden sm:inline-flex items-center gap-2 bg-red-500/10 hover:bg-red-500/20 active:bg-red-500/30 text-red-300 hover:text-red-200 border border-red-500/20 hover:border-red-400/40 font-semibold px-4 py-2 rounded-xl transition-all duration-200 text-xs shadow-sm"
              title="Sign out of VigiLERT"
            >
              <svg class="w-4 h-4" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
                <path d="M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4"/>
                <polyline points="16 17 21 12 16 7"/>
                <line x1="21" x2="9" y1="12" y2="12"/>
              </svg>
              <span>Logout</span>
            </button>

            <!-- Mobile Menu Toggle Button -->
            <button 
              @click="toggleMobileMenu" 
              class="sm:hidden text-white p-2 rounded-xl bg-white/5 border border-white/10 hover:bg-white/10 transition-colors focus:outline-none"
              aria-label="Toggle Navigation Menu"
            >
              <svg v-if="!showMobileMenu" class="w-6 h-6" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M4 6h16M4 12h16m-7 6h7" />
              </svg>
              <svg v-else class="w-6 h-6" fill="none" viewBox="0 0 24 24" stroke="currentColor">
                <path stroke-linecap="round" stroke-linejoin="round" stroke-width="2" d="M6 18L18 6M6 6l12 12" />
              </svg>
            </button>
          </div>

        </div>

        <!-- Mobile Navigation Drawer -->
        <transition name="drawer">
          <div v-if="showMobileMenu" class="sm:hidden border-t border-white/10 bg-[#0B2540] rounded-b-2xl shadow-2xl py-4 px-2 space-y-2">
            <!-- Mobile User Profile (Clickable to /profile) -->
            <router-link to="/profile" @click="closeMobileMenu" class="flex items-center gap-3 px-3 py-2.5 bg-white/5 hover:bg-white/10 rounded-xl border border-white/5 mb-3 transition-all group">
              <div class="w-10 h-10 rounded-full overflow-hidden border border-[#00B85C] bg-[#00B85C]/20 flex items-center justify-center font-bold text-white text-sm flex-shrink-0">
                <img 
                  v-if="authStore.photoURL" 
                  :src="authStore.photoURL" 
                  alt="Avatar"
                  class="w-full h-full object-cover" 
                />
                <span v-else>{{ (authStore.user?.displayName || authStore.user?.email || 'R')[0].toUpperCase() }}</span>
              </div>
              <div class="flex flex-col text-left min-w-0 flex-1">
                <span class="text-sm font-bold text-white truncate group-hover:text-[#00B85C] transition-colors">
                  {{ authStore.user?.displayName || authStore.user?.email || 'Rider' }}
                </span>
                <span class="text-[11px] text-[#00B85C] font-semibold flex items-center gap-1">
                  <span class="material-icons text-xs">manage_accounts</span>
                  Edit Profile & Security
                </span>
              </div>
            </router-link>

            <!-- Links -->
            <router-link to="/dashboard" class="app-nav-pill-mobile" @click="closeMobileMenu" prefetch>
              <span class="material-icons text-lg">dashboard</span>
              <span>Dashboard</span>
            </router-link>

            <router-link to="/emergency-contacts" class="app-nav-pill-mobile" @click="closeMobileMenu" prefetch>
              <span class="material-icons text-lg">contacts</span>
              <span>Emergency Contacts</span>
            </router-link>

            <router-link to="/trip-history" class="app-nav-pill-mobile" @click="closeMobileMenu" prefetch>
              <span class="material-icons text-lg">route</span>
              <span>Trip History</span>
            </router-link>

            <router-link to="/device-setup" class="app-nav-pill-mobile" @click="closeMobileMenu" prefetch>
              <span class="material-icons text-lg">settings_suggest</span>
              <span>Device Setup</span>
            </router-link>

            <router-link to="/profile" class="app-nav-pill-mobile" @click="closeMobileMenu" prefetch>
              <span class="material-icons text-lg">account_circle</span>
              <span>Profile Settings</span>
            </router-link>

            <!-- Mobile Logout -->
            <button 
              @click="handleLogout" 
              class="w-full flex items-center justify-center gap-2 bg-red-500/15 hover:bg-red-500/25 text-red-300 font-bold py-2.5 px-4 rounded-xl transition-all border border-red-500/25 mt-2 text-sm"
            >
              <span class="material-icons text-base">logout</span>
              <span>Sign Out</span>
            </button>
          </div>
        </transition>

      </div>
    </header>

    <!-- Main Application Views Outlet -->
    <main class="relative z-10 flex-1 w-full max-w-7xl mx-auto py-5 sm:py-7 px-3 sm:px-6 lg:px-8 pb-28 sm:pb-7">
      <router-view v-if="!authStore.loading" v-slot="{ Component }">
        <transition :name="pageTransitionName" mode="out-in">
          <component :is="Component" />
        </transition>
      </router-view>
      
      <!-- Global Loading State -->
      <div v-else class="flex flex-col justify-center items-center h-[70vh] gap-4">
        <div class="relative w-16 h-16 flex items-center justify-center">
          <div class="absolute inset-0 rounded-full border-2 border-[#00B85C]/20 border-t-[#00B85C] animate-spin"></div>
          <img src="/vigilert-logo.png" alt="VigiLERT" class="w-8 h-8 object-contain" />
        </div>
        <p class="text-sm font-semibold text-slate-400 animate-pulse tracking-wide">
          Connecting to VigiLERT System...
        </p>
      </div>
    </main>

    <!-- Fixed Mobile Bottom Navigation Bar with Center Raised Engine Control Button -->
    <nav v-if="authStore.isAuthenticated" class="sm:hidden fixed bottom-0 left-0 right-0 z-50 bg-[#0B2540]/95 backdrop-blur-lg border-t border-white/10 shadow-[0_-4px_24px_rgba(0,0,0,0.65)] px-1.5 py-1.5 grid grid-cols-5 items-end">
      <!-- 1. Dashboard -->
      <router-link to="/dashboard" class="mobile-tab-btn" prefetch>
        <svg class="w-5 h-5" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <path d="m3 9 9-7 9 7v11a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/>
          <polyline points="9 22 9 12 15 12 15 22"/>
        </svg>
        <span>Dashboard</span>
      </router-link>

      <!-- 2. Emergency Contacts -->
      <router-link to="/emergency-contacts" class="mobile-tab-btn" prefetch>
        <svg class="w-5 h-5" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <path d="M16 21v-2a4 4 0 0 0-4-4H6a4 4 0 0 0-4 4v2"/>
          <circle cx="9" cy="7" r="4"/>
          <path d="M22 21v-2a4 4 0 0 0-3-3.87"/>
          <path d="M16 3.13a4 4 0 0 1 0 7.75"/>
        </svg>
        <span>Contacts</span>
      </router-link>

      <!-- 3. CENTER: Prominent Raised Engine Control Dock Button -->
      <div class="relative flex flex-col items-center justify-end">
        <!-- Expanding Shockwave Burst Rings when pressed -->
        <div v-if="navBotAnim" class="absolute -top-4 w-14 h-14 pointer-events-none flex items-center justify-center z-0">
          <span v-for="n in 3" :key="n"
            :class="['nav-engine-ring', navBotAnim === 'start' ? 'nav-engine-ring-start' : 'nav-engine-ring-stop']"
            :style="{ animationDelay: `${(n - 1) * 0.18}s` }"></span>
        </div>

        <button
          type="button"
          @click="handleNavEngineToggle"
          :disabled="navEnginePending"
          :class="[
            'relative -top-4 w-14 h-14 rounded-full flex items-center justify-center transition-all duration-300 transform active:scale-90 border-[3px] shadow-2xl focus:outline-none',
            navBotAnim === 'start' ? 'nav-btn-punch' : navBotAnim === 'stop' ? 'nav-btn-shake' : '',
            navEnginePending
              ? 'bg-amber-500 border-amber-200 text-white shadow-amber-500/40 cursor-wait'
              : navEngineRunning
                ? 'bg-gradient-to-br from-red-500 to-rose-700 border-red-200 text-white shadow-[0_0_22px_rgba(239,68,68,0.7)] animate-pulse'
                : (navAlcoholDetected || !navHelmetPaired || !navMotorcyclePaired)
                  ? 'bg-[#061B2B] border-slate-600 text-slate-400 shadow-black/50'
                  : 'bg-gradient-to-br from-[#00B85C] to-[#087A45] border-emerald-200 text-white shadow-[0_0_22px_rgba(0,184,92,0.65)]'
          ]"
          :title="navEngineRunning ? 'Tap to Stop Engine' : 'Tap to Start Engine'"
        >
          <!-- Outer radar pulse when engine is running or ready -->
          <span
            v-if="navEngineRunning"
            class="absolute inset-0 rounded-full bg-red-500/40 animate-ping pointer-events-none"
          ></span>
          <span
            v-else-if="!navAlcoholDetected && navHelmetPaired && navMotorcyclePaired"
            class="absolute inset-0 rounded-full bg-[#00B85C]/30 animate-ping pointer-events-none"
          ></span>

          <span :class="['material-icons text-2xl relative z-10', navEnginePending ? 'animate-spin' : (navBotAnim ? 'nav-icon-spin' : '')]">
            {{ navEnginePending ? 'refresh' : 'power_settings_new' }}
          </span>
        </button>
        <span
          :class="[
            '-mt-3 text-[10px] font-extrabold tracking-tight leading-none pb-0.5',
            navEnginePending
              ? 'text-amber-400'
              : navEngineRunning
                ? 'text-red-400'
                : (!navAlcoholDetected && navHelmetPaired && navMotorcyclePaired)
                  ? 'text-[#00B85C]'
                  : 'text-slate-400'
          ]"
        >
          {{ navEnginePending ? 'Wait...' : navEngineRunning ? 'Stop' : 'Engine' }}
        </span>
      </div>

      <!-- 4. Trip History -->
      <router-link to="/trip-history" class="mobile-tab-btn" prefetch>
        <svg class="w-5 h-5" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <circle cx="12" cy="12" r="10"/>
          <polyline points="12 6 12 12 16 14"/>
        </svg>
        <span>Trips</span>
      </router-link>

      <!-- 5. Profile & Settings -->
      <router-link to="/profile" class="mobile-tab-btn" prefetch>
        <svg class="w-5 h-5" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
          <path d="M19 21v-2a4 4 0 0 0-4-4H9a4 4 0 0 0-4 4v2"/>
          <circle cx="12" cy="7" r="4"/>
        </svg>
        <span>Profile</span>
      </router-link>
    </nav>

    <!-- ⚡ GLOBAL ENGINE COMMAND POPUP MODAL (Always visible on both Mobile & Desktop views) -->
    <transition name="engine-modal">
      <div
        v-if="navEngineModal.show"
        class="fixed inset-0 z-[99999] flex items-center justify-center p-4 bg-black/80 backdrop-blur-md"
        @click.self="navEngineModal.show = false"
      >
        <div
          class="engine-modal-card relative overflow-hidden w-full max-w-sm rounded-3xl p-6 sm:p-7 text-center shadow-2xl border-2"
          :class="navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked'
            ? 'bg-[#2a0f14] border-red-500/70 shadow-[0_0_50px_rgba(239,68,68,0.45)]'
            : navEngineModal.action === 'start'
              ? 'bg-[#0B2540] border-[#00B85C]/80 shadow-[0_0_50px_rgba(0,184,92,0.45)]'
              : 'bg-[#1c1426] border-rose-400/70 shadow-[0_0_50px_rgba(244,63,94,0.45)]'"
        >
          <!-- Expanding Shockwave Burst Rings Inside Modal -->
          <div class="absolute inset-0 pointer-events-none flex items-center justify-center overflow-hidden">
            <span
              v-for="n in 3"
              :key="n"
              :class="[
                'modal-burst-ring',
                (navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked' || navEngineModal.action === 'stop')
                  ? 'modal-burst-ring-stop'
                  : 'modal-burst-ring-start'
              ]"
              :style="{ animationDelay: `${(n - 1) * 0.22}s` }"
            ></span>
          </div>

          <div class="relative z-10">
            <!-- Icon Circle -->
            <div class="relative mx-auto mb-4 w-20 h-20 flex items-center justify-center">
              <span
                v-if="navEngineModal.phase === 'success'"
                class="absolute inset-0 rounded-full animate-ping opacity-40"
                :class="navEngineModal.action === 'start' ? 'bg-[#00B85C]' : 'bg-red-400'"
              ></span>
              <div
                class="relative w-20 h-20 rounded-full flex items-center justify-center border-2 shadow-xl"
                :class="navEngineModal.phase === 'sending'
                  ? 'bg-amber-500/20 border-amber-400/60'
                  : (navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked')
                    ? 'bg-red-500/25 border-red-400/70'
                    : navEngineModal.action === 'start'
                      ? 'bg-[#00B85C]/25 border-[#00B85C]'
                      : 'bg-rose-500/25 border-rose-400'"
              >
                <span v-if="navEngineModal.phase === 'sending'" class="material-icons text-4xl text-amber-300 animate-spin">refresh</span>
                <span v-else-if="navEngineModal.phase === 'blocked'" class="material-icons text-4xl text-red-400 nav-btn-shake">block</span>
                <span v-else-if="navEngineModal.phase === 'error'" class="material-icons text-4xl text-red-400">error_outline</span>
                <span
                  v-else
                  class="material-icons text-4xl modal-check-pop"
                  :class="navEngineModal.action === 'start' ? 'text-[#00B85C]' : 'text-rose-400'"
                >power_settings_new</span>
              </div>
            </div>

            <!-- Badge -->
            <div
              class="inline-flex items-center gap-1.5 px-3 py-0.5 rounded-full text-[10px] font-black uppercase tracking-widest mb-2 border"
              :class="(navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked')
                ? 'bg-red-500/20 text-red-300 border-red-400/30'
                : navEngineModal.action === 'start'
                  ? 'bg-[#00B85C]/20 text-emerald-300 border-[#00B85C]/40'
                  : 'bg-rose-500/20 text-rose-300 border-rose-400/40'"
            >
              <span
                class="w-1.5 h-1.5 rounded-full animate-pulse"
                :class="(navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked') ? 'bg-red-400' : navEngineModal.action === 'start' ? 'bg-[#00B85C]' : 'bg-rose-400'"
              ></span>
              <span>
                {{ navEngineModal.phase === 'sending' ? 'Transmitting Signal' : navEngineModal.phase === 'blocked' ? 'Safety Interlock Active' : 'Command Executed' }}
              </span>
            </div>

            <!-- Title -->
            <h3 class="text-xl font-black text-white mb-1.5">
              {{ navEngineModal.phase === 'sending'
                ? (navEngineModal.action === 'start' ? 'Starting Engine...' : 'Stopping Engine...')
                : navEngineModal.phase === 'blocked'
                  ? 'Engine Start Blocked'
                  : navEngineModal.phase === 'error'
                    ? 'Command Failed'
                    : navEngineModal.action === 'start'
                      ? 'Engine Started!'
                      : 'Engine Stopped!' }}
            </h3>

            <!-- Description -->
            <p class="text-xs sm:text-sm text-white/80 mb-5 leading-relaxed">
              {{ navEngineModal.customMessage
                ? navEngineModal.customMessage
                : navEngineModal.phase === 'sending'
                  ? 'Sending ignition relay command to your motorcycle module...'
                  : navEngineModal.phase === 'error'
                    ? 'Could not reach Firebase. Please check your internet connection and try again.'
                    : navEngineModal.action === 'start'
                      ? 'START command delivered! Motorcycle ignition relay (GPIO 13) is now ON and live trip tracking is active.'
                      : 'STOP command delivered! Motorcycle ignition is cut off and Anti-Theft protection will arm in 10 seconds.' }}
            </p>

            <!-- Action Button -->
            <button
              v-if="navEngineModal.phase !== 'sending'"
              type="button"
              @click="navEngineModal.show = false"
              class="w-full py-3 rounded-xl font-bold text-sm transition-all shadow-lg"
              :class="(navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked')
                ? 'bg-red-600 hover:bg-red-700 text-white'
                : navEngineModal.action === 'start'
                  ? 'bg-gradient-to-r from-[#00B85C] to-[#087A45] hover:from-[#00c965] hover:to-[#0a8c4f] text-white'
                  : 'bg-white/15 hover:bg-white/25 text-white'"
            >
              {{ (navEngineModal.phase === 'error' || navEngineModal.phase === 'blocked') ? 'Understood' : 'OK' }}
            </button>
          </div>
        </div>
      </div>
    </transition>

    <!-- Bottom Footer Status Bar (Desktop/Tablet Only — hidden on mobile to eliminate clutter above mobile navigation) -->
    <footer class="hidden sm:block relative z-10 w-full border-t border-white/5 bg-[#061B2B]/90 backdrop-blur-md py-3 px-4 sm:px-6 lg:px-8 text-xs text-slate-400 mt-auto pb-3">
      <div class="max-w-7xl mx-auto flex flex-col sm:flex-row items-center justify-between gap-2">
        <div class="flex items-center flex-wrap justify-center sm:justify-start gap-x-2 gap-y-1 font-medium">
          <span class="text-white font-semibold">VigiLERT</span>
          <span>•</span>
          <span>Motorcycle Safety</span>
          <span>•</span>
          <span>Emergency Response</span>
          <span>•</span>
          <span>Anti-Theft Protection</span>
        </div>
        <div class="flex items-center gap-1.5 text-[#00B85C] font-semibold">
          <svg class="w-4 h-4" viewBox="0 0 24 24" fill="currentColor">
            <path fill-rule="evenodd" d="M12.516 2.17a.75.75 0 0 0-1.032 0 11.209 11.209 0 0 1-7.877 3.08.75.75 0 0 0-.722.515A12.74 12.74 0 0 0 2.25 9.75c0 5.942 4.064 10.933 9.563 12.348a.75.75 0 0 0 .374 0c5.499-1.415 9.563-6.406 9.563-12.348 0-1.39-.223-2.73-.635-3.985a.75.75 0 0 0-.722-.516l-.143.001c-2.996 0-5.717-1.17-7.734-3.08Zm3.094 8.016a.75.75 0 1 0-1.22-.872l-3.236 4.53L9.53 12.22a.75.75 0 0 0-1.06 1.06l2.25 2.25a.75.75 0 0 0 1.14-.094l3.75-5.25Z" clip-rule="evenodd" />
          </svg>
          <span>Secure & Trusted</span>
        </div>
      </div>
    </footer>

    <!-- Soft Motorcycle Rider Page-Crossing Transition Overlay (Login ↔ Registration) -->
    <RiderPageTransition
      :active="riderTransition.active"
      :direction="riderTransition.direction"
      :label="riderTransition.label"
      :run-id="riderTransition.runId"
    />

  </div>
</template>

<script setup>
import { ref, watch, onBeforeUnmount } from 'vue';
import { useRouter } from 'vue-router';
import { useAuthStore } from './stores/auth';
import { database } from './firebase/config';
import { ref as dbRef, onValue, set } from 'firebase/database';
import { initAlertAudioUnlock } from './utils/alertAudio';
import RiderPageTransition from './components/RiderPageTransition.vue';

initAlertAudioUnlock();

const router = useRouter();
const authStore = useAuthStore();
const showMobileMenu = ref(false);

// Soft Motorcycle Rider Page-Crossing Transition state (Login ↔ Register / Emergency Login)
const pageTransitionName = ref('page-fade');
const riderTransition = ref({
  active: false,
  direction: 'forward',
  label: 'Heading to Registration...',
  runId: 0
});
let riderTransitionTimer = null;

const triggerRiderPageCrossing = (direction, label) => {
  if (riderTransitionTimer) clearTimeout(riderTransitionTimer);
  riderTransition.value = {
    active: true,
    direction,
    label,
    runId: riderTransition.value.runId + 1
  };
  riderTransitionTimer = setTimeout(() => {
    riderTransition.value.active = false;
  }, 1480);
};

router.beforeEach((to, from) => {
  const fromPath = (from?.path || '').replace(/\/+$/, '');
  const toPath = (to?.path || '').replace(/\/+$/, '');

  if ((fromPath === '/login' || from?.name === 'Login') && (toPath === '/register' || to?.name === 'Register')) {
    pageTransitionName.value = 'page-slide-left';
    triggerRiderPageCrossing('forward', 'Heading to Registration...');
  } else if ((fromPath === '/register' || from?.name === 'Register') && (toPath === '/login' || to?.name === 'Login')) {
    pageTransitionName.value = 'page-slide-right';
    triggerRiderPageCrossing('backward', 'Returning to Sign In...');
  } else if ((fromPath === '/login' || from?.name === 'Login') && (toPath === '/emergency-login' || to?.name === 'EmergencyContactLogin')) {
    pageTransitionName.value = 'page-slide-left';
    triggerRiderPageCrossing('forward', 'Opening Guardian Portal...');
  } else if ((fromPath === '/emergency-login' || from?.name === 'EmergencyContactLogin') && (toPath === '/login' || to?.name === 'Login')) {
    pageTransitionName.value = 'page-slide-right';
    triggerRiderPageCrossing('backward', 'Returning to Rider Sign In...');
  } else {
    pageTransitionName.value = 'page-fade';
  }
});

// Live Engine Control & Device Pairing state for the center bottom-navigation button
const navEngineRunning = ref(false);
const navEnginePending = ref(false);
const navAlcoholDetected = ref(false);
const navHelmetPaired = ref(false);
const navMotorcyclePaired = ref(false);
const navBotAnim = ref('');
const navEngineModal = ref({
  show: false,
  action: 'start',
  phase: 'sending',
  customMessage: ''
});
let navBotAnimTimer = null;
let navModalTimer = null;

const triggerNavBotAnim = (type) => {
  if (navBotAnimTimer) clearTimeout(navBotAnimTimer);
  navBotAnim.value = type;
  navBotAnimTimer = setTimeout(() => {
    navBotAnim.value = '';
  }, 1100);
};

// Expose global modal controller so Dashboard.vue and App.vue share the exact same top-level modal
if (typeof window !== 'undefined') {
  window.__vigilertShowEngineModal = (opts = {}) => {
    if (navModalTimer) clearTimeout(navModalTimer);
    navEngineModal.value = {
      show: opts.show !== false,
      action: opts.action || 'start',
      phase: opts.phase || 'sending',
      customMessage: opts.customMessage || ''
    };
    if (opts.autoCloseMs) {
      navModalTimer = setTimeout(() => {
        navEngineModal.value.show = false;
      }, opts.autoCloseMs);
    }
  };
}

let navUnsubs = [];
const clearNavListeners = () => {
  navUnsubs.forEach((u) => {
    try { if (typeof u === 'function') u(); } catch {}
  });
  navUnsubs = [];
};

watch(
  () => authStore.user?.uid,
  (uid) => {
    clearNavListeners();
    if (!uid) {
      navEngineRunning.value = false;
      navAlcoholDetected.value = false;
      navHelmetPaired.value = false;
      navMotorcyclePaired.value = false;
      return;
    }

    let navLastHelmetPacket = 0;
    let navLastMotorcyclePacket = 0;
    let navHelmetInitDone = false;
    let navMotorcycleInitDone = false;
    let navLiveInitDone = false;
    let navPrevMpuSig = '';

    // 1. Live telemetry & Engine running status (cross-verifies Motorcycle ONLY when real MPU6050 floats change after initial snapshot)
    navUnsubs.push(
      onValue(dbRef(database, `helmet_public/${uid}/live`), (snap) => {
        const live = snap.val();
        if (!live) return;
        const mpuSig = live.mpu6050
          ? `${live.mpu6050.accelX}_${live.mpu6050.accelY}_${live.mpu6050.accelZ}_${live.mpu6050.roll}_${live.mpu6050.pitch}`
          : '';
        const isLiveHardwareChange = navLiveInitDone && Boolean(mpuSig) && mpuSig !== navPrevMpuSig;
        if (mpuSig) navPrevMpuSig = mpuSig;
        navLiveInitDone = true;

        if (isLiveHardwareChange) {
          navLastMotorcyclePacket = Date.now();
          navMotorcyclePaired.value = true;
        }
        if (live.engineRunning !== null && live.engineRunning !== undefined) {
          // Only show Stop (Engine Running) on bottom nav button if motorcycle module is actually online!
          navEngineRunning.value = Boolean(live.engineRunning) && (navMotorcyclePaired.value || navEnginePending.value);
          navEnginePending.value = false;
        }
      })
    );

    // 2. Alcohol danger status (also cross-verifies Helmet connection after initial snapshot)
    navUnsubs.push(
      onValue(dbRef(database, `helmet_public/${uid}/alcohol/status`), (snap) => {
        const d = snap.val();
        if (!d) {
          navAlcoholDetected.value = false;
          return;
        }
        const st = String(d.status || '').toLowerCase();
        navAlcoholDetected.value = st === 'danger' || d.detected === true || Number(d.sensorValue || 0) >= 1500;
        if (navHelmetInitDone) {
          navLastHelmetPacket = Date.now();
          navHelmetPaired.value = true;
        }
      })
    );

    // 3. Helmet heartbeat freshness
    navUnsubs.push(
      onValue(dbRef(database, `helmet_public/${uid}/devices/helmet`), (snap) => {
        const d = snap.val();
        if (!d || d.status !== 'On') {
          navHelmetInitDone = true;
          navHelmetPaired.value = false;
          return;
        }
        const hb = Number(d.timestamp || d.lastHeartbeat || d.uptime || 0);
        const now = Date.now();
        if (!navHelmetInitDone) {
          navHelmetInitDone = true;
          if (hb > 1700000000000 && Math.abs(now - hb) <= 25000) {
            navLastHelmetPacket = now;
            navHelmetPaired.value = true;
          } else {
            navHelmetPaired.value = false;
          }
          return;
        }
        navLastHelmetPacket = now;
        navHelmetPaired.value = true;
      })
    );

    // 4. Motorcycle heartbeat freshness (never assume online just because of stale engineRunning!)
    navUnsubs.push(
      onValue(dbRef(database, `helmet_public/${uid}/devices/motorcycle`), (snap) => {
        const d = snap.val();
        if (!d || d.status !== 'On') {
          navMotorcycleInitDone = true;
          navMotorcyclePaired.value = false;
          if (!navEnginePending.value) navEngineRunning.value = false;
          return;
        }
        const hb = Number(d.timestamp || d.lastHeartbeat || d.uptime || 0);
        const now = Date.now();
        if (!navMotorcycleInitDone) {
          navMotorcycleInitDone = true;
          if (hb > 1700000000000 && Math.abs(now - hb) <= 25000) {
            navLastMotorcyclePacket = now;
            navMotorcyclePaired.value = true;
          } else {
            navMotorcyclePaired.value = false;
            if (!navEnginePending.value) navEngineRunning.value = false;
          }
          return;
        }
        navLastMotorcyclePacket = now;
        navMotorcyclePaired.value = true;
      })
    );

    // 5. Periodic 25s local packet timeout check
    const navTimeoutInterval = setInterval(() => {
      const now = Date.now();
      if (navHelmetPaired.value && navLastHelmetPacket > 0 && now - navLastHelmetPacket > 25000) {
        navHelmetPaired.value = false;
      }
      if (navMotorcyclePaired.value && navLastMotorcyclePacket > 0 && now - navLastMotorcyclePacket > 25000) {
        navMotorcyclePaired.value = false;
        if (!navEnginePending.value) navEngineRunning.value = false;
      }
    }, 2500);
    navUnsubs.push(() => clearInterval(navTimeoutInterval));
  },
  { immediate: true }
);

onBeforeUnmount(() => {
  clearNavListeners();
});

const handleNavEngineToggle = async () => {
  const isBlockedStart = !navEngineRunning.value && (navAlcoholDetected.value || !navHelmetPaired.value || !navMotorcyclePaired.value);
  triggerNavBotAnim(isBlockedStart || navEngineRunning.value ? 'stop' : 'start');

  // 1. If Dashboard is currently active and registered its toggle handler, delegate directly (it calls window.__vigilertShowEngineModal)
  if (typeof window !== 'undefined' && typeof window.__vigilertToggleEngine === 'function') {
    window.__vigilertToggleEngine();
    return;
  }

  // 2. Direct standalone execution (works on any mobile screen or tab immediately!)
  if (navModalTimer) clearTimeout(navModalTimer);

  if (!navEngineRunning.value) {
    if (navAlcoholDetected.value) {
      navEngineModal.value = {
        show: true,
        action: 'start',
        phase: 'blocked',
        customMessage: '⚠️ Alcohol & drowsiness impairment detected on the rider! Engine ignition is locked for your safety.'
      };
      return;
    }
    if (!navHelmetPaired.value || !navMotorcyclePaired.value) {
      const missingMsg = !navHelmetPaired.value && !navMotorcyclePaired.value
        ? 'Both Smart Helmet and Motorcycle modules are offline. Power on both modules and your hotspot first.'
        : !navHelmetPaired.value
          ? 'Smart Helmet module is not connected. Please wear and power on your helmet before starting the engine.'
          : 'Motorcycle base module is offline. Turn on the motorcycle module power first.';
      navEngineModal.value = {
        show: true,
        action: 'start',
        phase: 'blocked',
        customMessage: missingMsg
      };
      return;
    }
  }

  const uid = authStore.user?.uid || 'DMIARybyNHVhzwAmrx2QQjdpSb13';
  const nextState = !navEngineRunning.value;
  navEnginePending.value = true;
  navEngineRunning.value = nextState;

  navEngineModal.value = {
    show: true,
    action: nextState ? 'start' : 'stop',
    phase: 'sending',
    customMessage: ''
  };

  try {
    const updates = [
      set(dbRef(database, `${uid}/engineControl/command`), nextState ? 'START' : 'STOP'),
      set(dbRef(database, `${uid}/engineControl/startButton`), nextState),
      set(dbRef(database, `${uid}/engineControl/stopButton`), !nextState),
      set(dbRef(database, `${uid}/engineControl/engineRunning`), nextState),
      set(dbRef(database, `helmet_public/${uid}/live/engineRunning`), nextState)
    ];
    if (nextState) {
      updates.push(set(dbRef(database, `helmet_public/${uid}/live/crashDetected`), false));
      updates.push(set(dbRef(database, `${uid}/engineControl/crashDetected`), false));
    }
    await Promise.all(updates);

    navEngineModal.value = {
      show: true,
      action: nextState ? 'start' : 'stop',
      phase: 'success',
      customMessage: ''
    };
    navModalTimer = setTimeout(() => {
      navEngineModal.value.show = false;
    }, 2600);
    setTimeout(() => {
      navEnginePending.value = false;
    }, 2500);
  } catch (err) {
    console.error('[NAV ENGINE] Toggle error:', err);
    navEngineRunning.value = !nextState;
    navEnginePending.value = false;
    navEngineModal.value = {
      show: true,
      action: nextState ? 'start' : 'stop',
      phase: 'error',
      customMessage: ''
    };
  }
};

const toggleMobileMenu = () => {
  showMobileMenu.value = !showMobileMenu.value;
};

const closeMobileMenu = () => {
  showMobileMenu.value = false;
};

const handleLogout = async () => {
  closeMobileMenu();
  try {
    await authStore.logout();
    router.push('/login');
  } catch (error) {
    console.error('Error logging out:', error);
  }
};

// Close mobile menu on route change
router.afterEach(() => {
  closeMobileMenu();
});
</script>

<style>
/* Global Nav Pill styles */
.app-nav-pill {
  @apply inline-flex items-center gap-2 px-3.5 py-2 text-xs lg:text-sm font-semibold text-slate-300 hover:text-white hover:bg-white/5 rounded-xl transition-all duration-200;
}

.app-nav-pill.router-link-active {
  @apply bg-[#00B85C] text-white shadow-lg shadow-[#00B85C]/25 font-bold;
}

.app-nav-pill-mobile {
  @apply flex items-center gap-3 px-4 py-3 rounded-xl text-sm font-semibold text-slate-300 hover:text-white hover:bg-white/5 transition-all;
}

.app-nav-pill-mobile.router-link-active {
  @apply bg-[#00B85C] text-white font-bold;
}

/* Mobile Bottom Tab styles */
.mobile-tab-btn {
  @apply flex flex-col items-center justify-center gap-1 py-1 px-3 text-[11px] font-semibold text-slate-400 hover:text-white transition-colors;
}

.mobile-tab-btn.router-link-active {
  @apply text-[#00B85C] font-bold;
}

/* Page transitions */
.page-fade-enter-active {
  transition: opacity 0.18s ease-out;
}

.page-fade-leave-active {
  transition: opacity 0.12s ease-in;
}

.page-fade-enter-from,
.page-fade-leave-to {
  opacity: 0;
}

/* Soft directional glide paired with the Motorcycle Rider crossing animation */
.page-slide-left-enter-active,
.page-slide-right-enter-active {
  transition: opacity 0.56s cubic-bezier(0.22, 1, 0.36, 1), transform 0.6s cubic-bezier(0.22, 1, 0.36, 1);
}

.page-slide-left-leave-active,
.page-slide-right-leave-active {
  transition: opacity 0.36s cubic-bezier(0.4, 0, 0.2, 1), transform 0.36s cubic-bezier(0.4, 0, 0.2, 1);
}

.page-slide-left-enter-from {
  opacity: 0;
  transform: translate3d(34px, 0, 0) scale(0.99);
}

.page-slide-left-leave-to {
  opacity: 0;
  transform: translate3d(-34px, 0, 0) scale(0.99);
}

.page-slide-right-enter-from {
  opacity: 0;
  transform: translate3d(-34px, 0, 0) scale(0.99);
}

.page-slide-right-leave-to {
  opacity: 0;
  transform: translate3d(34px, 0, 0) scale(0.99);
}

/* Mobile drawer animation */
.drawer-enter-active {
  transition: all 0.2s ease-out;
}

.drawer-leave-active {
  transition: all 0.15s ease-in;
}

.drawer-enter-from,
.drawer-leave-to {
  opacity: 0;
  transform: translateY(-8px);
}

/* Center Bottom-Nav Engine Button Press Animations */
.nav-engine-ring {
  position: absolute;
  width: 56px;
  height: 56px;
  border-radius: 9999px;
  border: 2.5px solid;
  opacity: 0;
  animation: nav-ring-burst 1s cubic-bezier(0.16, 1, 0.3, 1) forwards;
}
.nav-engine-ring-start { border-color: rgba(0, 184, 92, 0.9); }
.nav-engine-ring-stop  { border-color: rgba(248, 113, 113, 0.9); }

@keyframes nav-ring-burst {
  0%   { transform: scale(0.8); opacity: 0.95; }
  100% { transform: scale(2.6); opacity: 0; }
}

.nav-btn-punch { animation: nav-punch-anim 0.55s cubic-bezier(0.34, 1.56, 0.64, 1); }
.nav-btn-shake { animation: nav-shake-anim 0.45s ease-out; }

@keyframes nav-punch-anim {
  0%   { transform: scale(0.85); }
  50%  { transform: scale(1.18); }
  100% { transform: scale(1); }
}

@keyframes nav-shake-anim {
  0%, 100% { transform: translateX(0); }
  20% { transform: translateX(-5px); }
  40% { transform: translateX(5px); }
  60% { transform: translateX(-3px); }
  80% { transform: translateX(3px); }
}

.nav-icon-spin { animation: nav-rotate-icon 0.7s ease-in-out; }
@keyframes nav-rotate-icon {
  0%   { transform: rotate(0deg) scale(1); }
  50%  { transform: rotate(180deg) scale(1.25); }
  100% { transform: rotate(360deg) scale(1); }
}

/* Global Engine Command Popup Modal Animations */
.modal-burst-ring {
  position: absolute;
  width: 110px;
  height: 110px;
  border-radius: 9999px;
  border: 3px solid;
  opacity: 0;
  animation: modal-ring-expand 1.25s ease-out forwards;
}
.modal-burst-ring-start { border-color: rgba(0, 184, 92, 0.85); }
.modal-burst-ring-stop  { border-color: rgba(248, 113, 113, 0.85); }

@keyframes modal-ring-expand {
  0%   { transform: scale(0.4); opacity: 0.9; }
  100% { transform: scale(6.5); opacity: 0; }
}

.engine-modal-enter-active, .engine-modal-leave-active { transition: opacity 0.25s ease; }
.engine-modal-enter-from, .engine-modal-leave-to { opacity: 0; }
.engine-modal-enter-active .engine-modal-card { animation: engine-modal-pop 0.35s cubic-bezier(0.34, 1.56, 0.64, 1); }

@keyframes engine-modal-pop {
  from { transform: scale(0.8) translateY(20px); opacity: 0; }
  to   { transform: scale(1) translateY(0); opacity: 1; }
}
.modal-check-pop { animation: modal-check-pop-anim 0.5s cubic-bezier(0.34, 1.56, 0.64, 1); }
@keyframes modal-check-pop-anim {
  from { transform: scale(0) rotate(-45deg); }
  to   { transform: scale(1) rotate(0); }
}
</style>
