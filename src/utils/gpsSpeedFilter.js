import { ref } from 'vue';

const CALIBRATION_STORAGE_KEY = 'vigilert_speed_calibration_pct';

function loadCalibrationPct() {
  try {
    const raw = localStorage.getItem(CALIBRATION_STORAGE_KEY);
    if (raw === null || raw === undefined || raw === '') return 0;
    const parsed = Number(raw);
    if (!Number.isFinite(parsed)) return 0;
    return Math.max(-5, Math.min(15, Math.round(parsed)));
  } catch {
    return 0;
  }
}

/**
 * Reactive speedometer gauge calibration offset in percent (-5% to +15%).
 * - 0%  = True satellite GNSS ground speed (matches Waze / Google Maps / radar).
 * - +8% = Typical factory motorcycle speedometer alignment (UN ECE R39 clusters read 7-10% high).
 */
export const speedCalibrationPct = ref(loadCalibrationPct());

export function setSpeedCalibrationPct(pct) {
  const clamped = Math.max(-5, Math.min(15, Math.round(Number(pct) || 0)));
  speedCalibrationPct.value = clamped;
  try {
    localStorage.setItem(CALIBRATION_STORAGE_KEY, String(clamped));
  } catch {
    // Ignore storage quota / private-mode errors
  }
  // Immediately refresh calibrated diagnostic preview
  gpsDiagnostics.value = {
    ...gpsDiagnostics.value,
    calibratedSpeedKmh: applySpeedCalibration(gpsDiagnostics.value.rawSpeedKmh || 0)
  };
  return clamped;
}

export function applySpeedCalibration(rawKmh) {
  const num = Number(rawKmh);
  if (!Number.isFinite(num) || num <= 0) return 0;
  const factor = 1 + (speedCalibrationPct.value / 100);
  return Math.max(0, Math.round(num * factor * 10) / 10);
}

/**
 * Live GPS signal & velocity diagnostics displayed in SpeedDataSection / Dashboard.
 */
export const gpsDiagnostics = ref({
  accuracyM: null,
  method: 'Waiting for GPS',
  rawSpeedKmh: 0,
  calibratedSpeedKmh: 0,
  lastFixTime: 0,
  satellites: 0,
  quality: 'idle' // 'excellent' | 'good' | 'fair' | 'poor' | 'idle'
});

// Haversine distance in meters
export function computeMetersBetween(lat1, lon1, lat2, lon2) {
  const R = 6371000;
  const dLat = (lat2 - lat1) * Math.PI / 180;
  const dLon = (lon2 - lon1) * Math.PI / 180;
  const a =
    Math.sin(dLat / 2) * Math.sin(dLat / 2) +
    Math.cos(lat1 * Math.PI / 180) * Math.cos(lat2 * Math.PI / 180) *
    Math.sin(dLon / 2) * Math.sin(dLon / 2);
  const c = 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
  return R * c;
}

// Shared phone GNSS filter state (prevents competing watchPosition streams from fighting)
let lastProcessedTs = 0;
let lastValidFixTs = 0;
let lastDeltaPos = null;
let lastDeltaTs = 0;
let lastDeltaAcc = 999;
let phoneSmoothedKmh = 0;

// Shared hardware NEO-6M filter state
let hwSmoothedKmh = 0;

export function resetSpeedFilter() {
  phoneSmoothedKmh = 0;
  hwSmoothedKmh = 0;
  lastDeltaPos = null;
  lastDeltaTs = 0;
  lastDeltaAcc = 999;
}

function classifyAccuracy(accuracyM) {
  if (accuracyM === null || accuracyM === undefined || !Number.isFinite(accuracyM)) return 'idle';
  if (accuracyM <= 10) return 'excellent';
  if (accuracyM <= 25) return 'good';
  if (accuracyM <= 55) return 'fair';
  return 'poor';
}

/**
 * Process a browser GeolocationPosition into a zero-lag, accuracy-verified speed reading.
 * Deduplicates timestamps across multiple watchers so older cached fixes never overwrite newer fixes.
 */
export function processPhoneGpsFix(position, { forceZero = false } = {}) {
  if (!position || !position.coords) {
    return { duplicate: false, rawSpeed: 0, speed: 0, accuracy: 999, method: 'No Fix', timestamp: Date.now() };
  }

  const coords = position.coords;
  const lat = coords.latitude;
  const lng = coords.longitude;
  const accuracy = typeof coords.accuracy === 'number' && Number.isFinite(coords.accuracy) ? coords.accuracy : 999;
  const ts = typeof position.timestamp === 'number' && position.timestamp > 0 ? position.timestamp : Date.now();

  // Deduplicate if another watcher fires for the exact same (or an older) OS GNSS fix
  if (lastProcessedTs > 0 && ts <= lastProcessedTs + 120) {
    const existingCal = forceZero ? 0 : applySpeedCalibration(phoneSmoothedKmh);
    return {
      duplicate: true,
      rawSpeed: forceZero ? 0 : phoneSmoothedKmh,
      speed: existingCal,
      accuracy,
      method: gpsDiagnostics.value.method,
      timestamp: lastProcessedTs
    };
  }
  lastProcessedTs = ts;

  if (forceZero) {
    phoneSmoothedKmh = 0;
    lastDeltaPos = { lat, lng };
    lastDeltaTs = ts;
    lastDeltaAcc = accuracy;
    gpsDiagnostics.value = {
      accuracyM: Math.round(accuracy),
      method: 'Engine Off (Clamped)',
      rawSpeedKmh: 0,
      calibratedSpeedKmh: 0,
      lastFixTime: ts,
      satellites: gpsDiagnostics.value.satellites || 0,
      quality: classifyAccuracy(accuracy)
    };
    return { duplicate: false, rawSpeed: 0, speed: 0, accuracy, method: 'Engine Off (Clamped)', timestamp: ts };
  }

  let candidateKmh = null;
  let method = 'Waiting for GPS';

  // 1. Primary: Native GNSS Doppler speed (m/s -> km/h).
  // Carrier-shift Doppler velocity stays accurate to ~0.5 km/h even when horizontal position accuracy
  // briefly widens to 35-65m under trees, overpasses, or in a handlebar mount/pocket.
  const rawDopplerMs = coords.speed;
  const hasValidDoppler =
    rawDopplerMs !== null &&
    rawDopplerMs !== undefined &&
    Number.isFinite(rawDopplerMs) &&
    rawDopplerMs >= 0;

  if (hasValidDoppler && accuracy <= 65) {
    const dopplerKmh = rawDopplerMs * 3.6;
    if (dopplerKmh <= 220) {
      candidateKmh = dopplerKmh;
      method = 'GNSS Doppler';
      lastValidFixTs = ts;
    }
  }

  // 2. Fallback: Tight-window Haversine displacement delta (when browser/iOS reports speed === null)
  if (candidateKmh === null && accuracy <= 25 && lastDeltaPos && lastDeltaTs > 0 && lastDeltaAcc <= 25) {
    const dtSeconds = (ts - lastDeltaTs) / 1000;
    if (dtSeconds >= 0.7 && dtSeconds <= 8.0) {
      const distM = computeMetersBetween(lastDeltaPos.lat, lastDeltaPos.lng, lat, lng);
      // Use tighter minimum distance once moving so curves aren't dropped, while rejecting standing jitter
      const minMoveM = phoneSmoothedKmh >= 3
        ? Math.max(2.5, Math.min(accuracy, lastDeltaAcc) * 0.35)
        : Math.max(5.0, (accuracy + lastDeltaAcc) * 0.45);
      if (distM >= minMoveM) {
        const calcKmh = (distM / dtSeconds) * 3.6;
        if (calcKmh >= 2.0 && calcKmh <= 180) {
          candidateKmh = calcKmh;
          method = 'GPS Delta';
          lastValidFixTs = ts;
        }
      } else {
        candidateKmh = 0;
        method = 'GPS Delta';
        lastValidFixTs = ts;
      }
    }
  }

  // Update delta anchor for next fix (only advance anchor when dt >= 0.6s or first fix so high-rate callbacks don't divide tiny distances)
  if (!lastDeltaPos || (ts - lastDeltaTs) >= 600) {
    lastDeltaPos = { lat, lng };
    lastDeltaTs = ts;
    lastDeltaAcc = accuracy;
  }

  // 3. Handle momentary coarse fix (e.g., riding under a bridge/overpass where accuracy > 65m for 1-2s)
  if (candidateKmh === null) {
    const sinceLastGoodMs = ts - lastValidFixTs;
    if (phoneSmoothedKmh >= 5 && sinceLastGoodMs < 2500) {
      // Gently hold/decay briefly instead of collapsing to 0 km/h mid-ride!
      candidateKmh = phoneSmoothedKmh * 0.92;
      method = 'Signal Hold';
    } else {
      candidateKmh = 0;
      method = accuracy > 65 ? 'Weak GPS Signal' : 'Acquiring Speed';
    }
  }

  // 4. Smart Hysteresis Stationary Deadband
  // - From rest (< 2.0 km/h): require >= 2.5 km/h to suppress indoor/parked drift.
  // - While already moving (>= 2.0 km/h): track smoothly down to 1.0 km/h.
  if (phoneSmoothedKmh < 2.0) {
    if (candidateKmh < 2.5) candidateKmh = 0;
  } else {
    if (candidateKmh < 1.0) candidateKmh = 0;
  }

  // 5. Adaptive Low-Latency EMA Filter
  // High alpha (0.80) during acceleration/braking eliminates the 5-10 kph lag;
  // Moderate alpha (0.55) at steady cruise removes +-1 kph GPS jitter.
  if (candidateKmh === 0) {
    phoneSmoothedKmh = phoneSmoothedKmh < 4.5 ? 0 : phoneSmoothedKmh * 0.35;
    if (phoneSmoothedKmh < 1.2) phoneSmoothedKmh = 0;
  } else if (phoneSmoothedKmh < 0.5) {
    phoneSmoothedKmh = candidateKmh;
  } else {
    const delta = Math.abs(candidateKmh - phoneSmoothedKmh);
    const alpha = delta >= 4.0 ? 0.80 : 0.55;
    phoneSmoothedKmh = alpha * candidateKmh + (1 - alpha) * phoneSmoothedKmh;
  }

  const rawRounded = Math.round(phoneSmoothedKmh * 10) / 10;
  const calibrated = applySpeedCalibration(rawRounded);

  gpsDiagnostics.value = {
    accuracyM: Math.round(accuracy),
    method,
    rawSpeedKmh: rawRounded,
    calibratedSpeedKmh: calibrated,
    lastFixTime: ts,
    satellites: gpsDiagnostics.value.satellites || 0,
    quality: classifyAccuracy(accuracy)
  };

  return {
    duplicate: false,
    rawSpeed: rawRounded,
    speed: calibrated,
    accuracy,
    method,
    timestamp: ts
  };
}

/**
 * Process ESP32 NEO-6M hardware GPS speed reading with hysteresis, adaptive smoothing,
 * and optional motorcycle speedometer gauge calibration.
 */
export function processHardwareGpsSpeed(rawKmh, { engineRunning = true, satellites = 0, accuracyM = null } = {}) {
  const numericRaw = Number(rawKmh);
  if (!engineRunning || !Number.isFinite(numericRaw) || numericRaw < 0) {
    hwSmoothedKmh = 0;
    gpsDiagnostics.value = {
      accuracyM: accuracyM !== null ? Math.round(Number(accuracyM)) : null,
      method: engineRunning ? 'Hardware NEO-6M' : 'Engine Off (Clamped)',
      rawSpeedKmh: 0,
      calibratedSpeedKmh: 0,
      lastFixTime: Date.now(),
      satellites: Number(satellites) || 0,
      quality: Number(satellites) >= 7 ? 'excellent' : Number(satellites) >= 5 ? 'good' : Number(satellites) >= 4 ? 'fair' : 'poor'
    };
    return { rawSpeed: 0, speed: 0 };
  }

  let candidate = numericRaw;
  if (hwSmoothedKmh < 2.0) {
    if (candidate < 2.0) candidate = 0;
  } else {
    if (candidate < 0.8) candidate = 0;
  }

  if (candidate === 0) {
    hwSmoothedKmh = hwSmoothedKmh < 4.0 ? 0 : hwSmoothedKmh * 0.35;
    if (hwSmoothedKmh < 1.0) hwSmoothedKmh = 0;
  } else if (hwSmoothedKmh < 0.5) {
    hwSmoothedKmh = candidate;
  } else {
    const delta = Math.abs(candidate - hwSmoothedKmh);
    const alpha = delta >= 4.0 ? 0.80 : 0.60;
    hwSmoothedKmh = alpha * candidate + (1 - alpha) * hwSmoothedKmh;
  }

  const rawRounded = Math.round(hwSmoothedKmh * 10) / 10;
  const calibrated = applySpeedCalibration(rawRounded);

  gpsDiagnostics.value = {
    accuracyM: accuracyM !== null && Number.isFinite(Number(accuracyM)) ? Math.round(Number(accuracyM)) : null,
    method: 'Hardware NEO-6M',
    rawSpeedKmh: rawRounded,
    calibratedSpeedKmh: calibrated,
    lastFixTime: Date.now(),
    satellites: Number(satellites) || 0,
    quality: Number(satellites) >= 7 ? 'excellent' : Number(satellites) >= 5 ? 'good' : Number(satellites) >= 4 ? 'fair' : 'poor'
  };

  return { rawSpeed: rawRounded, speed: calibrated };
}
