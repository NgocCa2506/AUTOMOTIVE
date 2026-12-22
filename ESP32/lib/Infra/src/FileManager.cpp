#include "FileManager.h"
#include <SPIFFS.h>
#include <ArduinoJson.h>

FileManager::InUseFn FileManager::inUseFn = nullptr;
void FileManager::setInUseChecker(InUseFn fn) { inUseFn = fn; }

void FileManager::registerRoutes(WebServer* server) {
    // List all files
    server->on("/api/files/list", HTTP_GET, [server]() {
        handleListFiles(server);
    });

    // Get file content
    server->on("/api/files/get", HTTP_GET, [server]() {
        handleGetFile(server);
    });

    // Delete file - OPTIONS handler for CORS
    server->on("/api/files/delete", HTTP_OPTIONS, [server]() {
        server->sendHeader("Access-Control-Allow-Origin", "*");
        server->sendHeader("Access-Control-Allow-Methods", "DELETE, OPTIONS");
        server->sendHeader("Access-Control-Allow-Headers", "Content-Type");
        server->send(204);
    });

    // Delete file - DELETE handler
    server->on("/api/files/delete", HTTP_DELETE, [server]() {
        handleDeleteFile(server);
    });

    // SPIFFS info
    server->on("/api/files/info", HTTP_GET, [server]() {
        handleInfo(server);
    });
}

void FileManager::handleListFiles(WebServer* server) {
    server->sendHeader("Access-Control-Allow-Origin", "*");

    DynamicJsonDocument doc(4096);
    JsonArray files = doc.createNestedArray("files");

    File root = SPIFFS.open("/");
    if (!root || !root.isDirectory()) {
        doc["success"] = false;
        doc["message"] = "Cannot open SPIFFS root";
    } else {
        File file = root.openNextFile();
        while (file) {
            JsonObject fileObj = files.createNestedObject();
            fileObj["name"] = String(file.name());
            fileObj["size"] = file.size();
            file = root.openNextFile();
        }
        doc["success"] = true;
        doc["count"] = files.size();
    }

    String response;
    serializeJson(doc, response);
    server->send(200, "application/json", response);
}

void FileManager::handleGetFile(WebServer* server) {
    server->sendHeader("Access-Control-Allow-Origin", "*");

    if (!server->hasArg("name")) {
        server->send(400, "text/plain", "Missing 'name' parameter");
        return;
    }

    String filename = server->arg("name");
    if (!filename.startsWith("/")) {
        filename = "/" + filename;
    }

    if (!SPIFFS.exists(filename)) {
        server->send(404, "text/plain", "File not found");
        return;
    }

    File file = SPIFFS.open(filename, "r");
    if (!file) {
        server->send(500, "text/plain", "Cannot open file");
        return;
    }

    // For binary files, send as download
    server->sendHeader("Content-Disposition", "attachment; filename=" + String(file.name()));
    server->streamFile(file, "application/octet-stream");
    file.close();
}

void FileManager::handleDeleteFile(WebServer* server) {
    server->sendHeader("Access-Control-Allow-Origin", "*");
    server->sendHeader("Access-Control-Allow-Methods", "DELETE, OPTIONS");
    server->sendHeader("Access-Control-Allow-Headers", "Content-Type");

    if (!server->hasArg("name")) {
        server->send(400, "application/json", "{\"success\":false,\"message\":\"Missing 'name' parameter\"}");
        return;
    }

    String filename = server->arg("name");
    if (!filename.startsWith("/")) {
        filename = "/" + filename;
    }

    DynamicJsonDocument doc(256);

    if (inUseFn != nullptr && inUseFn(filename.c_str())) {
        doc["success"] = false;
        doc["message"] = "File is in use by STM32 update";
    } else if (!SPIFFS.exists(filename)) {
        doc["success"] = false;
        doc["message"] = "File not found";
    } else if (SPIFFS.remove(filename)) {
        doc["success"] = true;
        doc["message"] = "File deleted: " + filename;
        Serial.println("✓ File deleted: " + filename);
    } else {
        doc["success"] = false;
        doc["message"] = "Failed to delete file";
    }

    String response;
    serializeJson(doc, response);
    server->send(200, "application/json", response);
}

void FileManager::handleInfo(WebServer* server) {
    server->sendHeader("Access-Control-Allow-Origin", "*");

    DynamicJsonDocument doc(512);
    doc["success"] = true;
    doc["total_bytes"] = SPIFFS.totalBytes();
    doc["used_bytes"] = SPIFFS.usedBytes();
    doc["free_bytes"] = SPIFFS.totalBytes() - SPIFFS.usedBytes();
    doc["usage_percent"] = (SPIFFS.usedBytes() * 100) / SPIFFS.totalBytes();

    String response;
    serializeJson(doc, response);
    server->send(200, "application/json", response);
}
