#include "WeatherApp.h"
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <stdexcept>

WeatherApp::WeatherApp(const std::string& key) : apiKey(key) {}

bool WeatherApp::isValidApiKey() const {
    return !apiKey.empty() && apiKey != "YOUR_API_KEY_HERE";
}

std::string WeatherApp::urlEncode(const std::string& str) {
    std::string encoded;
    for (char c : str) {
        if (c == ' ') encoded += "%20";
        else if (std::isalnum(c) || c=='-'||c=='_'||c=='.'||c=='~') encoded += c;
        else encoded += c;
    }
    return encoded;
}

std::string WeatherApp::executeCurl(const std::string& url) {
    std::string tempFile = "temp_weather_response.json";
    std::string command = "curl -s --connect-timeout 10 --max-time 30 \"" + url + "\" > " + tempFile;
    int result = system(command.c_str());
    if(result != 0) { remove(tempFile.c_str()); throw std::runtime_error("Network request failed"); }

    std::ifstream file(tempFile);
    if(!file.is_open()) { remove(tempFile.c_str()); throw std::runtime_error("Failed to read response"); }

    std::string response, line;
    while(std::getline(file, line)) response += line;
    file.close();
    remove(tempFile.c_str());

    if(response.empty()) throw std::runtime_error("Empty response from server");
    return response;
}

bool WeatherApp::isValidJson(const std::string& json) {
    std::string trimmed = json;
    trimmed.erase(0, trimmed.find_first_not_of(" \t\n\r"));
    trimmed.erase(trimmed.find_last_not_of(" \t\n\r") + 1);
    return !trimmed.empty() && trimmed.front() == '{' && trimmed.back() == '}';
}

std::string WeatherApp::extractJsonValue(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\":";
    size_t pos = json.find(searchKey);
    if(pos == std::string::npos) return "";

    pos += searchKey.length();
    while(pos < json.length() && (json[pos]==' '||json[pos]=='\t')) pos++;

    if(pos >= json.length()) return "";

    std::string value;
    bool inQuotes = (json[pos]=='"');
    if(inQuotes) {
        pos++;
        while(pos < json.length() && json[pos]!='"') {
            if(json[pos]=='\\'){ pos++; if(pos<json.length()) value += json[pos]; }
            else value += json[pos];
            pos++;
        }
    } else {
        while(pos<json.length() && json[pos]!=',' && json[pos]!='}' && json[pos]!=']' &&
              json[pos]!=' ' && json[pos]!='\t' && json[pos]!='\n') {
            value += json[pos];
            pos++;
        }
    }
    return value;
}

std::string WeatherApp::extractWeatherDescription(const std::string& json) {
    size_t weatherPos = json.find("\"weather\":[");
    if(weatherPos==std::string::npos) return "Unknown";
    size_t descPos = json.find("\"description\":", weatherPos);
    if(descPos==std::string::npos) return "Unknown";
    std::string desc = extractJsonValue(json.substr(descPos), "description");
    return desc.empty() ? "Unknown" : desc;
}

void WeatherApp::checkApiErrors(const std::string& response) {
    std::string cod = extractJsonValue(response, "cod");
    if(cod=="404") throw std::runtime_error("City not found");
    else if(cod=="401") throw std::runtime_error("Invalid API key");
    else if(cod=="429") throw std::runtime_error("API rate limit exceeded");
    else if(!cod.empty() && cod!="200") {
        std::string msg = extractJsonValue(response, "message");
        throw std::runtime_error(msg.empty() ? "API Error" : msg);
    }
}

WeatherData WeatherApp::fetchWeather(const std::string& cityName) {
    if(cityName.empty()) throw std::invalid_argument("City name cannot be empty");

    std::string encodedCity = urlEncode(cityName);
    std::string url = "https://api.openweathermap.org/data/2.5/weather?q=" + encodedCity + "&appid=" + apiKey + "&units=metric";

    std::string response = executeCurl(url);
    if(!isValidJson(response)) throw std::runtime_error("Invalid response format");
    checkApiErrors(response);

    WeatherData data;
    data.temp = extractJsonValue(response, "temp");
    data.humidity = extractJsonValue(response, "humidity");
    data.wind = extractJsonValue(response, "speed");
    data.description = extractWeatherDescription(response);

    if(data.temp.empty()) data.temp = "N/A";
    if(data.humidity.empty()) data.humidity = "N/A";
    if(data.wind.empty()) data.wind = "N/A";
    if(data.description.empty()) data.description = "Unknown";

    return data;
}
