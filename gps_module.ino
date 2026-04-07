#include <TinyGPSPlus.h>

// ── GPS ──────────────────────────────────────────────────────────────────────
TinyGPSPlus gps;
#define GPS_RX_PIN  17       // GPIO17 — GPS TX wired here
#define GPS_TX_PIN  16       // Not connected; required by Serial2.begin()
#define GPS_BAUD    9600
#define GPS_TIMEOUT 30000    // ms to wait for a valid fix
// ────────────────────────────────────────────────────────────────────────────

void initGPS() {
  Serial2.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("GPS started — Serial2 RX=GPIO" + String(GPS_RX_PIN));
}

String getGPSLocation() {
  Serial.println("Waiting for GPS fix (timeout: " + String(GPS_TIMEOUT / 1000) + "s)...");
  unsigned long start = millis();

  while (millis() - start < GPS_TIMEOUT) {
    while (Serial2.available() > 0) {
      gps.encode(Serial2.read());
    }
    if (gps.location.isValid() && gps.location.isUpdated()) {
      char latBuf[12], lngBuf[12];
      dtostrf(gps.location.lat(), 1, 6, latBuf);
      dtostrf(gps.location.lng(), 1, 6, lngBuf);
      String link = "https://maps.google.com/?q=" + String(latBuf) + "," + String(lngBuf);
      Serial.println("Fix acquired: " + link);
      return link;
    }
    delay(10);  // yield to RTOS / reset watchdog
  }

  Serial.println("GPS timeout — no fix.");
  return "Location unavailable";
}
