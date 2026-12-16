#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>

const char* AP_SSID = "ESP32-OTA";
const char* AP_PASS = "12345678";  // minimal 8 karakter

const int LED_PIN = 2;
WebServer server(80);

unsigned long lastBlink = 0;
bool ledState = false;
unsigned long restartAt = 0;

const char page[] PROGMEM =
  "<meta name='viewport' content='width=device-width,initial-scale=1'>"
  "<h2>ESP32 OTA</h2>"
  "<form method='POST' action='/update' enctype='multipart/form-data'>"
  "<input type='file' name='update' accept='.bin'><br><br>"
  "<input type='submit' value='Upload'>"
  "</form>";

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("WiFi: ");
  Serial.println(AP_SSID);
  Serial.print("Buka di browser: http://");
  Serial.println(WiFi.softAPIP());  // biasanya 192.168.4.1

  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", page);
  });

  server.on("/update", HTTP_POST, []() {
    bool ok = !Update.hasError();
    server.send(200, "text/plain", ok ? "BERHASIL, restart..." : "GAGAL");
    if (ok) restartAt = millis() + 1000;
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (!Update.end(true)) Update.printError(Serial);
    }
  });

  server.begin();
}

void loop() {
  server.handleClient();

  if (millis() - lastBlink >= 1000) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
  }

  if (restartAt && millis() > restartAt) ESP.restart();
}
