// Type on a web page, read it on the oscilloscope. The ESP32 serves the page.
//
// Before the first build, copy credentials.h.template to credentials.h.

#include <Arduino.h>
#include <Glyphs.h>
#include <Scope.h>
#include <WiFi.h>

#include "Message.h"
#include "WebServer.h"
#include "credentials.h"

const float LEFT = 7;
const float LETTER_PITCH = 25;
const float GRID_X = 4.25;
const float GRID_Y = 5.5;
const float ROW_Y[ROWS] = {176, 106, 36};

const unsigned long CONNECT_MS = 15000;  // time for one attempt to join the network

Scope scope;

void drawMessage(const Message &message) {
  scope.clear();
  bool empty = true;
  for (size_t i = 0; i < CELLS; i++) {
    if (message[i] == ' ') continue;
    empty = false;
    addGlyph(scope, message[i], LEFT + (i % COLUMNS) * LETTER_PITCH, ROW_Y[i / COLUMNS], GRID_X,
             GRID_Y, MILITARY_FONT);
  }
  // The beam cannot be switched off, so an empty text is a cursor in the first cell
  if (empty) scope.addLine(LEFT, ROW_Y[0], LEFT + 4 * GRID_X, ROW_Y[0]);
}

void setRows(Message &message, const char *row1, const char *row2 = "", const char *row3 = "") {
  snprintf(message, sizeof(Message), "%-10.10s%-10.10s%-10.10s", row1, row2, row3);
}

// Tries again every CONNECT_MS while there is no connection. Returns false
// if an attempt has failed since the last connection.
bool keepConnected() {
  static unsigned long attemptStart = millis();
  static bool failed = false;
  static bool wasConnected = false;

  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected) {
    if (!wasConnected) Serial.printf("http://%s/\n", WiFi.localIP().toString().c_str());
    attemptStart = millis();
    failed = false;
  } else if (millis() - attemptStart >= CONNECT_MS) {
    Serial.println("no WiFi, trying again");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    attemptStart = millis();
    failed = true;
  }
  wasConnected = connected;
  return !failed;
}

void setup() {
  Serial.begin(115200);
  scope.begin();
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // power saving delays the messages
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  startWebServer();
  Serial.println("oscilloart: terminal");
}

// What to show until the first text arrives
void setStatus(Message &message, bool connecting) {
  if (WiFi.status() == WL_CONNECTED) {
    // An address can have 15 characters, so it needs two rows
    IPAddress ip = WiFi.localIP();
    char start[COLUMNS + 1], end[COLUMNS + 1];
    snprintf(start, sizeof(start), "%u.%u.", ip[0], ip[1]);
    snprintf(end, sizeof(end), "%u.%u", ip[2], ip[3]);
    setRows(message, "READY", start, end);
  } else {
    setRows(message, connecting ? "WIFI..." : "NO WIFI");
  }
}

void loop() {
  static Message shown = "";
  bool connecting = keepConnected();

  Message message;
  if (!receivedMessage(message)) setStatus(message, connecting);
  if (strcmp(message, shown) != 0) {
    memcpy(shown, message, sizeof(Message));
    drawMessage(message);
  }
  scope.show();
}
