const admin = require("firebase-admin");

// Initialize Firebase Admin SDK using environment variable (never hardcode service account files in git)
const serviceAccountPath = process.env.GOOGLE_APPLICATION_CREDENTIALS || "./service-account.json";
const targetUid = process.env.VIGILERT_DEVICE_UID;

if (!targetUid) {
  console.error("Error: Set VIGILERT_DEVICE_UID environment variable before generating a custom token.");
  process.exit(1);
}

admin.initializeApp({
  credential: admin.credential.cert(require(serviceAccountPath)),
  databaseURL: process.env.VITE_FIREBASE_DATABASE_URL || "https://vigilance-shield-default-rtdb.firebaseio.com"
});

// Generate a custom token for the ESP32 device
admin.auth().createCustomToken(targetUid)
  .then((customToken) => {
    console.log("Custom Token generated successfully.");
  })
  .catch((error) => {
    console.error("Error creating custom token:", error);
  });