#include "WebServer.h"

#include <Arduino.h>
#include <Glyphs.h>
#include <esp_http_server.h>

// src/terminal/index.html, embedded by PlatformIO with a zero at the end
extern const char PAGE[] asm("_binary_src_terminal_index_html_start");

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static Message lastMessage;
static bool hasMessage = false;

bool receivedMessage(Message &message) {
  portENTER_CRITICAL(&lock);
  bool received = hasMessage;
  if (received) memcpy(message, lastMessage, sizeof(Message));
  portEXIT_CRITICAL(&lock);
  return received;
}

static void storeMessage(const Message &message) {
  portENTER_CRITICAL(&lock);
  memcpy(lastMessage, message, sizeof(Message));
  hasMessage = true;
  portEXIT_CRITICAL(&lock);
}

static bool canBeDrawn(const Message &message) {
  for (size_t i = 0; i < CELLS; i++) {
    if (message[i] != ' ' && glyphPath(MILITARY_FONT, message[i]) == nullptr) return false;
  }
  return true;
}

static void setHeaders(httpd_req_t *request, const char *type) {
  httpd_resp_set_type(request, type);
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
}

static esp_err_t sendPage(httpd_req_t *request) {
  setHeaders(request, "text/html; charset=utf-8");
  return httpd_resp_send(request, PAGE, HTTPD_RESP_USE_STRLEN);
}

// The page draws the same letters, so it gets their shapes from here
static esp_err_t sendFont(httpd_req_t *request) {
  String json = "{";
  for (size_t i = 0; i < MILITARY_FONT.count; i++) {
    const Glyph &glyph = MILITARY_FONT.glyphs[i];
    if (i > 0) json += ',';
    json += '"';
    json += glyph.letter;
    json += "\":\"";
    json += glyph.path;
    json += '"';
  }
  json += '}';
  setHeaders(request, "application/json");
  return httpd_resp_send(request, json.c_str(), json.length());
}

static esp_err_t sendText(httpd_req_t *request) {
  Message message;
  if (!receivedMessage(message)) {
    memset(message, ' ', CELLS);
    message[CELLS] = 0;
  }
  setHeaders(request, "text/plain");
  return httpd_resp_send(request, message, CELLS);
}

static esp_err_t receiveMessage(httpd_req_t *request) {
  if (request->method == HTTP_GET) return ESP_OK;  // a new connection

  // Messages with a wrong length are read and ignored. An error closes the
  // connection, so a message that is longer than the buffer does that.
  uint8_t buffer[128];
  httpd_ws_frame_t frame = {};
  frame.payload = buffer;
  esp_err_t error = httpd_ws_recv_frame(request, &frame, sizeof(buffer));
  if (error != ESP_OK) return error;
  if (frame.type != HTTPD_WS_TYPE_TEXT || frame.len != CELLS) return ESP_OK;

  Message message;
  memcpy(message, buffer, CELLS);
  message[CELLS] = 0;
  if (canBeDrawn(message)) storeMessage(message);
  return ESP_OK;
}

static void addHandler(httpd_handle_t server, const char *uri, esp_err_t (*handler)(httpd_req_t *),
                       bool isWebSocket = false) {
  httpd_uri_t route = {};
  route.uri = uri;
  route.method = HTTP_GET;
  route.handler = handler;
  route.is_websocket = isWebSocket;
  ESP_ERROR_CHECK(httpd_register_uri_handler(server, &route));
}

void startWebServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.core_id = 0;
  config.lru_purge_enable = true;  // a new page replaces the oldest connection
  httpd_handle_t server = nullptr;
  ESP_ERROR_CHECK(httpd_start(&server, &config));
  addHandler(server, "/", sendPage);
  addHandler(server, "/font", sendFont);
  addHandler(server, "/text", sendText);
  addHandler(server, "/ws", receiveMessage, true);
}
