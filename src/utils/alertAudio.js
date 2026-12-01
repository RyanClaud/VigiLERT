// ═══════════════════════════════════════════════════════════════════════════
// VigiLERT — Reliable Cross-Platform Alert Audio Engine
// ═══════════════════════════════════════════════════════════════════════════
// Fixes intermittent silent alerts on Mobile (Android/iOS PWA) & Desktop by:
//  1. Preloading & unlocking a singleton <audio> element + Web AudioContext
//     on the user's very first tap/click/keypress anywhere in the app.
//  2. Falling back instantly to a Web Audio API multi-tone alarm synthesizer
//     if the MP3 cannot play (browser autoplay policy, slow load, offline).
//  3. Separating programmatic stops (e.g. engine start / alert clear) from
//     manual user mutes so automatic resets NEVER silence future alerts!
// ═══════════════════════════════════════════════════════════════════════════

let sharedAudioEl = null;
let sharedAudioCtx = null;
let isAudioUnlocked = false;
let unlockListenersAttached = false;

let activeSynthTimer = null;
let activeSynthOscillators = [];
let activeOnEndCallback = null;

// Track rapid-duplicate protection & brief per-type user mute
let lastPlayedType = '';
let lastPlayedAt = 0;
const userMutedTypes = new Map(); // alertType -> mutedUntilTimestamp
let pendingAlertWhenUnlocked = null; // { alertType, onEnd, queuedAt }

function getOrCreateAudioContext() {
  if (typeof window === 'undefined') return null;
  const AudioCtx = window.AudioContext || window.webkitAudioContext;
  if (!AudioCtx) return null;
  if (!sharedAudioCtx) {
    try {
      sharedAudioCtx = new AudioCtx();
    } catch {
      return null;
    }
  }
  return sharedAudioCtx;
}

function getOrCreateAudioElement() {
  if (typeof window === 'undefined' || typeof Audio === 'undefined') return null;
  if (!sharedAudioEl) {
    sharedAudioEl = new Audio('/sounds/alert.mp3');
    sharedAudioEl.preload = 'auto';
    sharedAudioEl.volume = 1.0;
    try {
      sharedAudioEl.load();
    } catch {}
  }
  return sharedAudioEl;
}

/**
 * Unlock both Web Audio API and the singleton HTML5 <audio> element on first user gesture.
 */
export function unlockAlertAudio() {
  if (typeof window === 'undefined') return;

  // 1. Unlock Web AudioContext
  const ctx = getOrCreateAudioContext();
  if (ctx) {
    try {
      if (ctx.state === 'suspended') {
        ctx.resume().catch(() => {});
      }
      // Play a 1-sample silent buffer to satisfy iOS Safari audio unlock
      const buf = ctx.createBuffer(1, 1, 22050);
      const src = ctx.createBufferSource();
      src.buffer = buf;
      src.connect(ctx.destination);
      src.start(0);
    } catch {}
  }

  // 2. Unlock singleton <audio> element silently (only if not currently playing a real alert)
  const el = getOrCreateAudioElement();
  if (el && !isAudioUnlocked) {
    if (el.paused) {
      const prevMuted = el.muted;
      el.muted = true;
      const p = el.play();
      if (p && typeof p.then === 'function') {
        p.then(() => {
          // Only pause if a real alert didn't just start during the promise
          if (el.muted) {
            el.pause();
            el.currentTime = 0;
            el.muted = prevMuted;
          }
          isAudioUnlocked = true;
          flushPendingAlertAudio();
        }).catch(() => {
          el.muted = prevMuted;
        });
      } else {
        el.muted = prevMuted;
        isAudioUnlocked = true;
        flushPendingAlertAudio();
      }
    } else {
      isAudioUnlocked = true;
      flushPendingAlertAudio();
    }
  } else if (isAudioUnlocked) {
    flushPendingAlertAudio();
  }
}

function flushPendingAlertAudio() {
  if (!pendingAlertWhenUnlocked) return;
  const pending = pendingAlertWhenUnlocked;
  pendingAlertWhenUnlocked = null;
  // Play queued alert if it arrived within the last 12 seconds
  if (Date.now() - pending.queuedAt < 12000) {
    playAlertAudio(pending.alertType, { onEnd: pending.onEnd, force: true });
  }
}

/**
 * Attach global passive user-gesture listeners once at app startup so audio unlocks immediately.
 */
export function initAlertAudioUnlock() {
  if (typeof window === 'undefined' || unlockListenersAttached) return;
  unlockListenersAttached = true;

  // Preload MP3 right away so it's cached in memory before any alert arrives
  getOrCreateAudioElement();

  const handleGesture = () => {
    unlockAlertAudio();
  };

  window.addEventListener('pointerdown', handleGesture, { passive: true, capture: true });
  window.addEventListener('touchstart', handleGesture, { passive: true, capture: true });
  window.addEventListener('click', handleGesture, { passive: true, capture: true });
  window.addEventListener('keydown', handleGesture, { passive: true, capture: true });
}

function stopSynthesizedAlarm() {
  if (activeSynthTimer) {
    clearTimeout(activeSynthTimer);
    activeSynthTimer = null;
  }
  activeSynthOscillators.forEach((osc) => {
    try {
      osc.stop();
      osc.disconnect();
    } catch {}
  });
  activeSynthOscillators = [];
}

/**
 * Guaranteed Web Audio API emergency siren / alarm fallback.
 * Plays immediately with zero network/decode latency whenever MP3 playback fails or is blocked.
 */
function playSynthesizedAlarm(alertType = 'general', onEnd = null) {
  stopSynthesizedAlarm();
  const ctx = getOrCreateAudioContext();
  if (!ctx) return false;

  try {
    if (ctx.state === 'suspended') {
      ctx.resume().catch(() => {});
    }
    if (ctx.state === 'suspended') {
      return false;
    }

    const type = String(alertType || 'general').toLowerCase();
    const isCritical = ['crash', 'danger', 'theft', 'alcohol', 'helmet'].includes(type);
    const notes = isCritical
      ? [
          { freq: 980, dur: 0.16, gap: 0.04 },
          { freq: 1420, dur: 0.16, gap: 0.04 },
          { freq: 980, dur: 0.16, gap: 0.04 },
          { freq: 1420, dur: 0.16, gap: 0.12 },
          { freq: 980, dur: 0.16, gap: 0.04 },
          { freq: 1420, dur: 0.16, gap: 0.04 },
          { freq: 980, dur: 0.16, gap: 0.04 },
          { freq: 1420, dur: 0.22, gap: 0.05 }
        ]
      : [
          { freq: 880, dur: 0.14, gap: 0.06 },
          { freq: 1175, dur: 0.18, gap: 0.12 },
          { freq: 880, dur: 0.14, gap: 0.06 },
          { freq: 1175, dur: 0.22, gap: 0.05 }
        ];

    let cursor = ctx.currentTime + 0.02;
    notes.forEach((n) => {
      const osc = ctx.createOscillator();
      const gain = ctx.createGain();
      osc.type = isCritical ? 'sawtooth' : 'triangle';
      osc.frequency.setValueAtTime(n.freq, cursor);

      gain.gain.setValueAtTime(0.001, cursor);
      gain.gain.linearRampToValueAtTime(0.28, cursor + 0.015);
      gain.gain.exponentialRampToValueAtTime(0.001, cursor + n.dur);

      osc.connect(gain);
      gain.connect(ctx.destination);
      osc.start(cursor);
      osc.stop(cursor + n.dur + 0.01);
      activeSynthOscillators.push(osc);

      cursor += n.dur + n.gap;
    });

    const totalMs = Math.ceil((cursor - ctx.currentTime) * 1000) + 100;
    activeSynthTimer = setTimeout(() => {
      stopSynthesizedAlarm();
      if (typeof onEnd === 'function') onEnd();
    }, totalMs);

    return true;
  } catch {
    return false;
  }
}

/**
 * Play the VigiLERT notification/alarm sound reliably.
 *
 * @param {string} alertType - 'crash' | 'theft' | 'alcohol' | 'helmet' | 'speed' | 'danger' | 'warning' | 'general'
 * @param {object} [opts]
 * @param {Function} [opts.onStart] - Called when sound begins playing
 * @param {Function} [opts.onEnd]   - Called when sound finishes playing
 * @param {boolean} [opts.force]    - Bypass brief duplicate/mute window
 */
export function playAlertAudio(alertType = 'general', { onStart = null, onEnd = null, force = false } = {}) {
  const type = String(alertType || 'general').toLowerCase();
  const now = Date.now();

  if (!force) {
    // Only suppress if the user explicitly muted THIS SAME alert type within the last 6 seconds
    const mutedUntil = userMutedTypes.get(type) || 0;
    if (now < mutedUntil) {
      console.log(`[AUDIO] Suppressing muted ${type} alert (${((mutedUntil - now) / 1000).toFixed(1)}s left)`);
      return false;
    }

    // Brief 1.5s debounce for identical duplicate triggers
    if (lastPlayedType === type && now - lastPlayedAt < 1500) {
      return false;
    }
  }

  // Stop any currently active playback WITHOUT muting future alerts
  stopAlertAudio({ userInitiated: false });

  lastPlayedType = type;
  lastPlayedAt = now;
  activeOnEndCallback = onEnd;

  const el = getOrCreateAudioElement();
  if (el) {
    try {
      el.muted = false;
      el.volume = 1.0;
      el.currentTime = 0;

      el.onended = () => {
        const cb = activeOnEndCallback;
        activeOnEndCallback = null;
        if (typeof cb === 'function') cb();
      };

      const playPromise = el.play();
      if (typeof onStart === 'function') onStart();

      if (playPromise && typeof playPromise.then === 'function') {
        playPromise
          .then(() => {
            isAudioUnlocked = true;
          })
          .catch((err) => {
            console.warn('[AUDIO] MP3 play blocked/failed, trying Web Audio synthesizer fallback:', err?.name || err);
            const synthStarted = playSynthesizedAlarm(type, () => {
              const cb = activeOnEndCallback;
              activeOnEndCallback = null;
              if (typeof cb === 'function') cb();
            });
            if (!synthStarted) {
              // Browser strictly blocked audio before any user tap -> queue to play immediately on first tap!
              pendingAlertWhenUnlocked = { alertType: type, onEnd, queuedAt: Date.now() };
            }
          });
      }
      return true;
    } catch (err) {
      console.warn('[AUDIO] HTML5 Audio exception, using Web Audio fallback:', err);
    }
  }

  // Fallback directly to Web Audio synthesizer
  if (typeof onStart === 'function') onStart();
  const ok = playSynthesizedAlarm(type, onEnd);
  if (!ok) {
    pendingAlertWhenUnlocked = { alertType: type, onEnd, queuedAt: Date.now() };
  }
  return ok;
}

/**
 * Stop active alert audio immediately.
 *
 * @param {object} [opts]
 * @param {boolean} [opts.userInitiated] - True ONLY when user explicitly taps "Mute Alarm" / "Stop Sound".
 *                                         Programmatic stops (engine start, alert cleared) NEVER mute future alerts!
 * @param {string} [opts.alertType]      - Optional alert type to mute briefly when userInitiated is true.
 */
export function stopAlertAudio({ userInitiated = false, alertType = '' } = {}) {
  pendingAlertWhenUnlocked = null;
  stopSynthesizedAlarm();

  if (sharedAudioEl) {
    try {
      sharedAudioEl.onended = null;
      sharedAudioEl.pause();
      sharedAudioEl.currentTime = 0;
    } catch {}
  }

  activeOnEndCallback = null;

  if (userInitiated) {
    const typeToMute = String(alertType || lastPlayedType || '').toLowerCase();
    if (typeToMute) {
      // Only suppress repeated re-triggers of THIS SAME alert type for 6 seconds;
      // a different urgent alert (e.g. Crash or Alcohol) will STILL play immediately!
      userMutedTypes.set(typeToMute, Date.now() + 6000);
    }
  }
}
