#pragma once
#include <document.h>

#include <string>

bool loadConfig(rapidjson::Document& confJson, std::string confFilePath);
bool saveConfig(rapidjson::Document& confJson, std::string confFilePath);
