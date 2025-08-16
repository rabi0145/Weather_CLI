
#pragma once
#include <string>

struct WeatherData {
    std::string temp;
    std::string description;
    std::string humidity;
    std::string wind;
};

class WeatherApp {
private:
    std::string apiKey;

    std::string urlEncode(const std::string& str);
    std::string executeCurl(const std::string& url);
    bool isValidJson(const std::string& json);
    std::string extractJsonValue(const std::string& json, const std::string& key);
    std::string extractWeatherDescription(const std::string& json);
    void checkApiErrors(const std::string& response);

public:
    WeatherApp(const std::string& key);
    bool isValidApiKey() const;

    // Returns WeatherData instead of printing
    WeatherData fetchWeather(const std::string& cityName);
};

