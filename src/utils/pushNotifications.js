// ═══════════════════════════════════════════════════════════════════════════
// VigiLERT — Mobile Push Notification & FCM Service
// ═══════════════════════════════════════════════════════════════════════════
// Supports:
//   1. Native PWA Service Worker Push Notifications (Android & iOS 16.4+ PWA)
//   2. Mobile Haptic Vibration Patterns for critical safety events
//   3. Firebase Cloud Messaging (FCM) Device Token Registration in RTDB
// ═══════════════════════════════════════════════════════════════════════════

import { app, database } from '../firebase/config';
import { ref as dbRef, update } from 'firebase/database';

// Deduplication map to avoid spamming identical push alerts within 4 seconds
const recentPushCache = new Map();
const PUSH_COOLDOWN_MS = 4000;

/**
 * Check if browser/device supports Web Push Notifications
 */
export function isPushSupported() {
  return typeof window !== 'undefined' && 'Notification' in window;
}

/**
 * Get current notification permission state: 'granted' | 'denied' | 'default' | 'unsupported'
 */
export function getNotificationPermission() {
  if (!isPushSupported()) return 'unsupported';
  return Notification.permission;
}

/**
 * Request notification permission from the user, register Service Worker & FCM token (if VAPID configured),
 * and dispatch an immediate welcome test push notification on mobile/desktop.
 */
export async function requestPushPermission({ uid = null, role = 'rider' } = {}) {
  if (!isPushSupported()) {
    return { granted: false, permission: 'unsupported', reason: 'Notifications are not supported by this browser.' };
  }

  try {
    const permission = await Notification.requestPermission();
    if (permission !== 'granted') {
      return { granted: false, permission };
    }

    // Trigger short haptic feedback on mobile
    if ('vibrate' in navigator) {
      try { navigator.vibrate([120, 60, 120]); } catch {}
    }

    // Attempt FCM token registration if firebase/messaging is supported & VAPID key is available
    let fcmToken = null;
    try {
      const { getMessaging, getToken, isSupported } = await import('firebase/messaging');
      const supported = await isSupported();
      if (supported && 'serviceWorker' in navigator) {
        const swReg = await navigator.serviceWorker.register('/firebase-messaging-sw.js');
        const vapidKey = import.meta.env.VITE_FIREBASE_VAPID_KEY;
        if (vapidKey) {
          const messaging = getMessaging(app);
          fcmToken = await getToken(messaging, {
            vapidKey,
            serviceWorkerRegistration: swReg
          });

          if (fcmToken && uid) {
            const tokenKey = fcmToken.slice(-24).replace(/[.#$[\]/]/g, '_');
            const tokenPayload = {
              token: fcmToken,
              role,
              platform: navigator.userAgent,
              updatedAt: Date.now()
            };
            await update(dbRef(database, `users/${uid}/fcmTokens/${tokenKey}`), tokenPayload).catch(() => {});
            await update(dbRef(database, `helmet_public/${uid}/fcmTokens/${tokenKey}`), tokenPayload).catch(() => {});
          }
        }
      }
    } catch (fcmErr) {
      console.debug('[PUSH] FCM token registration skipped (using native PWA Service Worker notifications):', fcmErr);
    }

    // Send confirmation push notification immediately so user verifies it on their mobile screen
    await sendMobilePushNotification({
      title: '🛡️ VigiLERT Mobile Alerts Enabled',
      body: role === 'guardian'
        ? 'You will now receive instant mobile notifications for rider crash, anti-theft, alcohol, overspeed, and SOS alerts.'
        : 'You will now receive instant mobile notifications for crash, anti-theft, alcohol, helmet, and SOS alerts.',
      type: 'success',
      tag: 'vigilert-push-welcome',
      url: role === 'guardian' && uid ? `/emergency-dashboard/${uid}` : '/dashboard',
      force: true
    });

    return { granted: true, permission: 'granted', token: fcmToken };
  } catch (err) {
    console.error('[PUSH] Error requesting notification permission:', err);
    return { granted: false, permission: getNotificationPermission(), error: err.message };
  }
}

/**
 * Send a native mobile/desktop push notification via the active PWA Service Worker
 * (or fallback to standard Notification API).
 */
export async function sendMobilePushNotification({
  title,
  body = '',
  type = 'info',
  tag = '',
  url = '/dashboard',
  force = false
} = {}) {
  if (!isPushSupported() || Notification.permission !== 'granted') {
    return false;
  }

  const resolvedTag = tag || `vigilert-${type}`;
  const dedupeKey = `${resolvedTag}:${title}:${body}`;
  const now = Date.now();

  if (!force && recentPushCache.has(dedupeKey)) {
    const lastSent = recentPushCache.get(dedupeKey);
    if (now - lastSent < PUSH_COOLDOWN_MS) {
      return false;
    }
  }
  recentPushCache.set(dedupeKey, now);

  // Determine urgency & vibration pattern by alert type
  const isCritical = ['crash', 'danger', 'theft', 'alcohol', 'sos'].includes(type);
  const isWarning = ['warning', 'speed'].includes(type);

  const vibratePattern = isCritical
    ? [400, 120, 400, 120, 600]
    : isWarning
      ? [250, 100, 250]
      : [150, 60, 150];

  // Trigger mobile device vibration
  if ('vibrate' in navigator) {
    try { navigator.vibrate(vibratePattern); } catch {}
  }

  const options = {
    body: body || 'Tap to open VigiLERT safety dashboard.',
    icon: '/pwa-192x192.png',
    badge: '/pwa-192x192.png',
    vibrate: vibratePattern,
    tag: resolvedTag,
    renotify: true,
    requireInteraction: isCritical,
    silent: false,
    data: {
      url,
      type,
      timestamp: now
    }
  };

  try {
    // 1. Prefer Service Worker showNotification (Required for Android Chrome & iOS PWA)
    if ('serviceWorker' in navigator) {
      let reg = await navigator.serviceWorker.getRegistration();
      if (!reg) {
        reg = await navigator.serviceWorker.register('/firebase-messaging-sw.js').catch(() => null);
      }
      if (reg && typeof reg.showNotification === 'function') {
        await reg.showNotification(title, options);
        return true;
      }
    }

    // 2. Fallback to standard desktop Window Notification constructor
    const notif = new Notification(title, options);
    notif.onclick = () => {
      window.focus();
      notif.close();
    };
    return true;
  } catch (err) {
    console.warn('[PUSH] Notification dispatch fallback:', err);
    try {
      new Notification(title, { body: options.body, icon: options.icon });
      return true;
    } catch {
      return false;
    }
  }
}
