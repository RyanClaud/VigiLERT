import { initializeApp } from 'firebase/app';
import { getAuth } from 'firebase/auth';
import { getDatabase } from 'firebase/database';

// Support Vite environment variables (.env) with safe fallback for zero-downtime deployment
const firebaseConfig = {
  apiKey: import.meta.env.VITE_FIREBASE_API_KEY || "AIzaSyCF6b0rG26cqljudVDw13eH9Q9FyAyzVfc",
  authDomain: import.meta.env.VITE_FIREBASE_AUTH_DOMAIN || "vigilance-shield.firebaseapp.com",
  databaseURL: import.meta.env.VITE_FIREBASE_DATABASE_URL || "https://vigilance-shield-default-rtdb.firebaseio.com",
  projectId: import.meta.env.VITE_FIREBASE_PROJECT_ID || "vigilance-shield",
  storageBucket: import.meta.env.VITE_FIREBASE_STORAGE_BUCKET || "vigilance-shield.firebasestorage.app",
  messagingSenderId: import.meta.env.VITE_FIREBASE_MESSAGING_SENDER_ID || "771024278683",
  appId: import.meta.env.VITE_FIREBASE_APP_ID || "1:771024278683:web:5dffc3102fa3b1a67ee23e"
};

export const app = initializeApp(firebaseConfig);
export { firebaseConfig };
export const auth = getAuth(app);
export const database = getDatabase(app);
