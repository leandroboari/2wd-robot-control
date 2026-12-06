#include "WebUi.h"
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "WebPage.h"
#include "config.h"

static WebServer server(80);
static Robot* robotPtr = nullptr;
static SemaphoreHandle_t robotLock = nullptr;

// Segura a trava do robô enquanto o objeto existir.
struct RobotGuard {
  RobotGuard() { xSemaphoreTake(robotLock, portMAX_DELAY); }
  ~RobotGuard() { xSemaphoreGive(robotLock); }
};

static void sendJson(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

static void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

static void handleStatus() {
  String json;
  {
    RobotGuard g;
    json = robotPtr->statusJson();
  }
  sendJson(200, json);
}

static void handleJoy() {
  float x = server.arg("x").toFloat();
  float y = server.arg("y").toFloat();
  float v = server.hasArg("v") ? server.arg("v").toFloat() : 0;
  bool ok;
  {
    RobotGuard g;
    if (v <= 0) v = robotPtr->params.vMax;
    ok = robotPtr->joystick(x, y, v);
  }
  sendJson(ok ? 200 : 409, ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"ocupado\"}");
}

static void handleStop() {
  {
    RobotGuard g;
    robotPtr->stop();
  }
  sendJson(200, "{\"ok\":true}");
}

static void handleItinerary() {
  String body = server.arg("plain");
  Serial.printf("Web: itinerario recebido (%u bytes):\n%s\n", body.length(), body.c_str());
  int count;
  {
    RobotGuard g;
    count = robotPtr->startItinerary(body);
  }
  if (count < 0) {
    sendJson(400, "{\"ok\":false,\"error\":\"itinerario invalido\"}");
  } else {
    sendJson(200, String("{\"ok\":true,\"count\":") + count + "}");
  }
}

static void startWifi() {
  WiFi.setHostname(HOSTNAME);

  if (strlen(WIFI_SSID) > 0) {
    Serial.printf("Conectando a rede \"%s\"", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(250);
      Serial.print('.');
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("Tico conectado. Abra http://%s ou http://%s.local\n",
                    WiFi.localIP().toString().c_str(), HOSTNAME);
      return;
    }
    Serial.println(F("Nao conectou. Criando a rede propria do Tico."));
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Rede Wi-Fi \"%s\" (senha \"%s\"). Abra http://%s\n", AP_SSID, AP_PASSWORD,
                WiFi.softAPIP().toString().c_str());
}

static void serverTask(void*) {
  for (;;) {
    server.handleClient();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void webBegin(Robot& robot, SemaphoreHandle_t lock) {
  robotPtr = &robot;
  robotLock = lock;

  startWifi();
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/joy", HTTP_GET, handleJoy);
  server.on("/api/stop", HTTP_POST, handleStop);
  server.on("/api/itinerary", HTTP_POST, handleItinerary);
  server.onNotFound([] { server.send(404, "text/plain", "Nao encontrado"); });
  server.begin();

  xTaskCreatePinnedToCore(serverTask, "web", 8192, nullptr, 1, nullptr, 0);
}
