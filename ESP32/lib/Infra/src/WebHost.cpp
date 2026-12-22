/**
 * @file    WebHost.cpp
 * @brief   HTTP server: /api/download (Supabase -> SPIFFS), /api/files/... (FileManager), 404 logging.
 */
#include "WebHost.h"
#include "FirmwareDownloader.h"
#include "FileManager.h"
#include <ArduinoJson.h>

static WebServer* server = nullptr;

static void handleDownload() {
    if (server == nullptr) return;

    Serial.println("\n=== POST /api/download received ===");

    // Always send CORS headers first
    server->sendHeader("Access-Control-Allow-Origin", "*");
    server->sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    server->sendHeader("Access-Control-Allow-Headers", "Content-Type");

    // Get request body
    String body = server->arg("plain");
    Serial.println("Request body: " + body);

    if (body.length() == 0) {
        Serial.println("✗ Empty request body!");
        DynamicJsonDocument errorDoc(256);
        errorDoc["success"] = false;
        errorDoc["message"] = "Request body rỗng";
        String response;
        serializeJson(errorDoc, response);
        server->send(400, "application/json", response);
        return;
    }

    DynamicJsonDocument requestDoc(1024);
    DeserializationError error = deserializeJson(requestDoc, body);

    if (error) {
        Serial.println("✗ JSON parse error: " + String(error.c_str()));
        DynamicJsonDocument errorDoc(256);
        errorDoc["success"] = false;
        errorDoc["message"] = "Invalid JSON: " + String(error.c_str());
        String response;
        serializeJson(errorDoc, response);
        server->send(400, "application/json", response);
        return;
    }

    String fileUrl = requestDoc["url"].as<String>();
    String version = requestDoc["version"].as<String>();
    String name = requestDoc["name"].as<String>();

    Serial.println("File: " + name);
    Serial.println("Version: " + version);
    Serial.println("URL: " + fileUrl);

    DynamicJsonDocument doc(512);

    if (fileUrl.length() == 0) {
        doc["success"] = false;
        doc["message"] = "URL không hợp lệ";
        Serial.println("✗ URL rỗng!");
    } else {
        Serial.println("▶ Bắt đầu tải file...");
        FirmwareDownloader::downloadAndSave(fileUrl, version, name);

        doc["success"] = true;
        doc["message"] = "Đã tải " + name + " xuống SPIFFS thành công!";
        Serial.println("✓ Hoàn thành!");
    }

    String response;
    serializeJson(doc, response);
    server->send(200, "application/json", response);
    Serial.println("✓ Response sent: " + response);
}

void WebHost_Create(int port)
{
    server = new WebServer(port);

    server->on("/api/download", HTTP_OPTIONS, []() {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server->send(204);
    });
    server->on("/api/download", HTTP_POST, handleDownload);
    FileManager::registerRoutes(server);

    server->onNotFound([]() {
        Serial.printf("✗ 404 Not Found: %s %s\n",
                      server->method() == HTTP_GET ? "GET" : server->method() == HTTP_POST ? "POST" : "OTHER",
                      server->uri().c_str());
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->send(404, "text/plain", "Not Found");
    });
}

void WebHost_Start(void)
{
    server->begin();
    Serial.println("✓ API Server đã khởi động!");
}

void WebHost_MainFunction(void)
{
    if (server != nullptr) { server->handleClient(); }
}

WebServer* WebHost_GetServer(void) { return server; }
