#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>

extern TinyGPSPlus gps;  // defined in gps_module.ino

// ── Credentials ─────────────────────────────────────────────────────────────
const char* WIFI_SSID     = "Muskato";
const char* WIFI_PASSWORD = "zoozsoozoo";

const char* ACCOUNT_SID  = "xxxxxxx";
const char* AUTH_TOKEN   = "xxxxxxx";

// Twilio WhatsApp Sandbox number (or your approved WhatsApp sender)
const char* FROM_NUMBER  = "whatsapp:+14155238886";
const char* TO_NUMBER    = "whatsapp:+14708367544"; // TODO: change this into Vector<Contact> {name: String, contact: String}
const char* MESSAGE_BODY = "Hi! I don't feel safe. Here's my location: ";
// ────────────────────────────────────────────────────────────────────────────

// Vector<Contact> {name: String, contact: String}


// Encode a string to Base64 (used for HTTP Basic Auth)
String base64Encode(const String& input) {
  const char* b64chars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String out;
  int i = 0;
  unsigned char buf3[3], buf4[4];
  int len = input.length();
  const char* bytes = input.c_str();

  while (len--) {
    buf3[i++] = *bytes++;
    if (i == 3) {
      buf4[0] = (buf3[0] & 0xfc) >> 2;
      buf4[1] = ((buf3[0] & 0x03) << 4) + ((buf3[1] & 0xf0) >> 4);
      buf4[2] = ((buf3[1] & 0x0f) << 2) + ((buf3[2] & 0xc0) >> 6);
      buf4[3] = buf3[2] & 0x3f;
      for (i = 0; i < 4; i++) out += b64chars[buf4[i]];
      i = 0;
    }
  }
  if (i) {
    for (int j = i; j < 3; j++) buf3[j] = 0;
    buf4[0] = (buf3[0] & 0xfc) >> 2;
    buf4[1] = ((buf3[0] & 0x03) << 4) + ((buf3[1] & 0xf0) >> 4);
    buf4[2] = ((buf3[1] & 0x0f) << 2) + ((buf3[2] & 0xc0) >> 6);
    buf4[3] = buf3[2] & 0x3f;
    for (int j = 0; j < i + 1; j++) out += b64chars[buf4[j]];
    while (i++ < 3) out += '=';
  }
  return out;
}

// URL-encode a string for application/x-www-form-urlencoded bodies
String urlEncode(const String& s) {
  String out;
  for (int i = 0; i < s.length(); i++) {
    char c = s[i];
    if (isAlphaNumeric(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += c;
    } else {
      char buf[4];
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
      out += buf;
    }
  }
  return out;
}

void sendWhatsApp(const String& location) {
  WiFiClientSecure client;
  client.setInsecure();  // Skip TLS cert verification (fine for hobby use)

  HTTPClient http;
  String url = String("https://api.twilio.com/2010-04-01/Accounts/") +
               ACCOUNT_SID + "/Messages";

  http.begin(client, url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  // Basic Auth header: base64(ACCOUNT_SID:AUTH_TOKEN)
  String credentials = base64Encode(String(ACCOUNT_SID) + ":" + AUTH_TOKEN);
  http.addHeader("Authorization", "Basic " + credentials);

  // POST body
  String fullMessage = String(MESSAGE_BODY) + location;
  String body = "To="    + urlEncode(TO_NUMBER)   +
                "&From=" + urlEncode(FROM_NUMBER)  +
                "&Body=" + urlEncode(fullMessage);

  int httpCode = http.POST(body);

  if (httpCode > 0) {
    Serial.printf("HTTP %d\n", httpCode);
    if (httpCode == 201) {
      Serial.println("Message queued successfully!");
    } else {
      Serial.println("Response: " + http.getString());
    }
  } else {
    Serial.printf("POST failed: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(500);

  initGPS();  // start GPS early — overlaps with WiFi connect time

  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    while (Serial2.available() > 0) {  // feed GPS while waiting for WiFi
      gps.encode(Serial2.read());
    }
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());

  String location = getGPSLocation();
  sendWhatsApp(location);
}

void loop() {
  // Message is sent once on boot; nothing to do here.
}
