#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <Arduino.h>
#include <WebServer.h>

class FileManager {
public:
    typedef bool (*InUseFn)(const char* path);
    static void registerRoutes(WebServer* server);
    static void setInUseChecker(InUseFn fn);     // file used by an update -> delete refused

private:
    static InUseFn inUseFn;
    static void handleListFiles(WebServer* server);
    static void handleGetFile(WebServer* server);
    static void handleDeleteFile(WebServer* server);
    static void handleInfo(WebServer* server);
};

#endif
