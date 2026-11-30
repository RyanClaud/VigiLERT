/* eslint-disable no-undef */
// ═══════════════════════════════════════════════════════════════════════════
// VigiLERT — Firebase Cloud Messaging & Mobile Push Notification Worker
// ═══════════════════════════════════════════════════════════════════════════

importScripts('https://www.gstatic.com/firebasejs/10.14.1/firebase-app-compat.js');
importScripts('https://www.gstatic.com/firebasejs/10.14.1/firebase-messaging-compat.js');

firebase.initializeApp({
  apiKey: "AIzaSyCF6b0rG26cqljudVDw13eH9Q9FyAyzVfc",
  authDomain: "vigilance-shield.firebaseapp.com",
  databaseURL: "https://vigilance-shield-default-rtdb.firebaseio.com",
  projectId: "vigilance-shield",
  storageBucket: "vigilance-shield.firebasestorage.app",
  messagingSenderId: "771024278683",
  appId: "1:771024278683:web:5dffc3102fa3b1a67ee23e"
});

try {
  const messaging = firebase.messaging();

  // Handle background FCM push notifications when the app/browser is closed
  messaging.onBackgroundMessage((payload) => {
    const notificationTitle = payload.notification?.title || payload.data?.title || '🚨 VigiLERT Safety Alert';
    const notificationOptions = {
      body: payload.notification?.body || payload.data?.body || 'Emergency event detected on your VigiLERT system.',
      icon: '/pwa-192x192.png',
      badge: '/pwa-192x192.png',
      vibrate: [400, 120, 400, 120, 600],
      tag: payload.data?.tag || 'vigilert-safety-alert',
      renotify: true,
      requireInteraction: true,
      data: {
        url: payload.data?.url || '/dashboard'
      }
    };

    self.registration.showNotification(notificationTitle, notificationOptions);
  });
} catch (err) {
  // Messaging compat fallback if browser doesn't support PushManager
}

// Handle user tapping on the mobile push notification banner
self.addEventListener('notificationclick', (event) => {
  event.notification.close();
  const targetUrl = event.notification?.data?.url || '/dashboard';

  event.waitUntil(
    clients.matchAll({ type: 'window', includeUncontrolled: true }).then((windowClients) => {
      for (const client of windowClients) {
        if (client.url.includes(self.location.origin) && 'focus' in client) {
          client.navigate(targetUrl);
          return client.focus();
        }
      }
      if (clients.openWindow) {
        return clients.openWindow(targetUrl);
      }
    })
  );
});
