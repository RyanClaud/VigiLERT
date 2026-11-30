// src/utils/reverseGeocode.js
// Unified, CORS-safe, deduplicated & cached reverse geocoding utility.
// Eliminates Nominatim HTTP 429 / CORS blocks by:
// 1. Coalescing concurrent requests for the same ~110m grid cell (3 decimal places)
// 2. Persisting resolved addresses in memory + localStorage
// 3. Using BigDataCloud's fast CORS-enabled Client Reverse Geocode API as primary
//    with a rate-limited, header-clean Nominatim fallback (no forbidden User-Agent header).

const STORAGE_KEY = 'vigilert_geocode_cache_v2';
const memoryCache = new Map();
const inFlightRequests = new Map();
let lastNetworkFetchTime = 0;

// Load persisted cache from localStorage on module init
try {
  const raw = localStorage.getItem(STORAGE_KEY);
  if (raw) {
    const parsed = JSON.parse(raw);
    if (parsed && typeof parsed === 'object') {
      for (const [k, v] of Object.entries(parsed)) {
        if (typeof v === 'string' && v.length > 0) {
          memoryCache.set(k, v);
        }
      }
    }
  }
} catch {
  // Ignore storage parse errors
}

function persistCache() {
  try {
    // Keep most recent 250 entries in localStorage
    const entries = Array.from(memoryCache.entries()).slice(-250);
    const obj = Object.fromEntries(entries);
    localStorage.setItem(STORAGE_KEY, JSON.stringify(obj));
  } catch {
    // Ignore storage quota errors
  }
}

/**
 * Resolve latitude & longitude into a clean human-readable address string.
 * Safe for high-frequency calls (GPS watch, Leaflet marker updates, trip recorder, weather).
 *
 * @param {number|string} lat
 * @param {number|string} lng
 * @param {object} [opts]
 * @param {boolean} [opts.shortCityOnly] - If true, returns city/municipality name for weather cards
 * @returns {Promise<string>}
 */
export async function reverseGeocodeLocation(lat, lng, opts = {}) {
  const numLat = parseFloat(lat);
  const numLng = parseFloat(lng);
  if (isNaN(numLat) || isNaN(numLng) || (numLat === 0 && numLng === 0)) {
    return opts.shortCityOnly ? 'Current Location' : '';
  }

  // ~110m grid cell key (3 decimal places) prevents GPS micro-jitter from spamming new requests
  const gridKey = `${numLat.toFixed(3)},${numLng.toFixed(3)}`;
  const cacheKey = opts.shortCityOnly ? `city:${gridKey}` : `addr:${gridKey}`;
  const coordFallback = opts.shortCityOnly
    ? 'Current Location'
    : `${numLat.toFixed(5)}, ${numLng.toFixed(5)}`;

  // 1. Instant hit from memory/localStorage cache
  if (memoryCache.has(cacheKey)) {
    return memoryCache.get(cacheKey);
  }

  // 2. Coalesce concurrent requests for the exact same grid cell
  if (inFlightRequests.has(cacheKey)) {
    return inFlightRequests.get(cacheKey);
  }

  const requestPromise = (async () => {
    try {
      // Primary: BigDataCloud Free Client-Side Reverse Geocoding API (CORS-enabled, no rate-limit 429 block)
      const bdcUrl = `https://api.bigdatacloud.net/data/reverse-geocode-client?latitude=${numLat}&longitude=${numLng}&localityLanguage=en`;
      const bdcRes = await fetch(bdcUrl);
      if (bdcRes.ok) {
        const data = await bdcRes.json();
        const locality = data.locality || '';
        const city = data.city || '';
        const principalSubdivision = data.principalSubdivision || '';

        if (opts.shortCityOnly) {
          const shortName = locality || city || principalSubdivision || 'Current Location';
          memoryCache.set(cacheKey, shortName);
          persistCache();
          return shortName;
        }

        const parts = [];
        if (locality) parts.push(locality);
        if (city && city !== locality) parts.push(city);
        if (principalSubdivision && principalSubdivision !== city && principalSubdivision !== locality) {
          parts.push(principalSubdivision);
        }
        const formatted = parts.join(', ');
        if (formatted) {
          // Also populate the city cache key simultaneously so weather doesn't need another request!
          const shortName = locality || city || principalSubdivision;
          if (shortName) memoryCache.set(`city:${gridKey}`, shortName);
          memoryCache.set(cacheKey, formatted);
          persistCache();
          return formatted;
        }
      }

      // Secondary Fallback: Nominatim (strictly rate-limited >= 2.5s between calls, NO custom headers to avoid CORS preflight)
      const now = Date.now();
      if (now - lastNetworkFetchTime < 2500) {
        return coordFallback;
      }
      lastNetworkFetchTime = now;

      const nomUrl = `https://nominatim.openstreetmap.org/reverse?lat=${numLat}&lon=${numLng}&format=json&addressdetails=1`;
      const nomRes = await fetch(nomUrl);
      if (nomRes.ok) {
        const nomData = await nomRes.json();
        const addr = nomData.address || {};

        if (opts.shortCityOnly) {
          const shortName =
            addr.city ||
            addr.town ||
            addr.municipality ||
            addr.village ||
            addr.county ||
            addr.state ||
            'Current Location';
          memoryCache.set(cacheKey, shortName);
          persistCache();
          return shortName;
        }

        const parts = [];
        if (addr.road) parts.push(addr.road);
        if (addr.suburb || addr.village) parts.push(addr.suburb || addr.village);
        if (addr.city || addr.town || addr.municipality) {
          parts.push(addr.city || addr.town || addr.municipality);
        }
        const formatted =
          parts.join(', ') ||
          nomData.display_name?.split(',').slice(0, 3).join(',').trim() ||
          coordFallback;

        memoryCache.set(cacheKey, formatted);
        persistCache();
        return formatted;
      }
    } catch {
      // Quietly fall back to coordinates without console spam
    }
    // Cache fallback briefly in memory so we don't hammer offline/blocked networks on every GPS tick
    memoryCache.set(cacheKey, coordFallback);
    return coordFallback;
  })().finally(() => {
    inFlightRequests.delete(cacheKey);
  });

  inFlightRequests.set(cacheKey, requestPromise);
  return requestPromise;
}
