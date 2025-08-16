#include <iostream>
#include <string>
#include <cstdlib>
#include <sstream>

class WeatherApp {
private:
    std::string apiKey;
    
    // Execute curl command and return response
    std::string executeCurl(const std::string& url) {
        std::string command = "curl -s \"" + url + "\"";
        char buffer[128];
        std::string result = "";
        
        FILE* pipe = popen(command.c_str(), "r");
        if (!pipe) {
            return "";
        }
        
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            result += buffer;
        }
        
        pclose(pipe);
        return result;
    }
    
    // Simple JSON value extractor (basic implementation)
    std::string extractJsonValue(const std::string& json, const std::string& key) {
        std::string searchKey = "\"" + key + "\":";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) {
            return "";
        }
        
        pos += searchKey.length();
        
        // Skip whitespace
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t')) {
            pos++;
        }
        
        if (pos >= json.length()) return "";
        
        std::string value = "";
        bool inQuotes = (json[pos] == '"');
        
        if (inQuotes) {
            pos++; // Skip opening quote
            while (pos < json.length() && json[pos] != '"') {
                value += json[pos];
                pos++;
            }
        } else {
            // Number or boolean
            while (pos < json.length() && json[pos] != ',' && json[pos] != '}' && json[pos] != ']') {
                value += json[pos];
                pos++;
            }
        }
        
        return value;
    }
    
    // Extract nested JSON value (for weather.main.description)
    std::string extractNestedValue(const std::string& json, const std::string& path) {
        if (path == "weather.0.description") {
            size_t weatherPos = json.find("\"weather\":[");
            if (weatherPos == std::string::npos) return "";
            
            size_t descPos = json.find("\"description\":", weatherPos);
            if (descPos == std::string::npos) return "";
            
            return extractJsonValue(json.substr(descPos), "description");
        }
        return "";
    }

public:
    WeatherApp(const std::string& key) : apiKey(key) {}
    
    void fetchWeather(const std::string& cityName) {
        std::cout << "Fetching weather for " << cityName << "...\n\n";
        
        // Construct API URL
        std::string url = "https://api.openweathermap.org/data/2.5/weather?q=" + 
                         cityName + "&appid=" + apiKey + "&units=metric";
        
        // Make API request
        std::string response = executeCurl(url);
        
        if (response.empty()) {
            std::cout << "Error: Could not fetch weather data.\n";
            return;
        }
        
        // Check for API errors
        if (response.find("\"cod\":404") != std::string::npos) {
            std::cout << "Error: City not found.\n";
            return;
        }
        
        // Parse and display weather data
        displayWeatherData(response, cityName);
    }
    
    void displayWeatherData(const std::string& jsonResponse, const std::string& cityName) {
        std::string temp = extractJsonValue(jsonResponse, "temp");
        std::string humidity = extractJsonValue(jsonResponse, "humidity");
        std::string windSpeed = extractJsonValue(jsonResponse, "speed");
        std::string description = extractNestedValue(jsonResponse, "weather.0.description");
        
        std::cout << "=== Weather in " << cityName << " ===\n";
        std::cout << "Temperature: " << temp << "°C\n";
        std::cout << "Condition: " << description << "\n";
        std::cout << "Humidity: " << humidity << "%\n";
        std::cout << "Wind Speed: " << windSpeed << " m/s\n";
        std::cout << "========================\n";
    }
};

int main() {
    // You need to replace this with your actual OpenWeatherMap API key
    std::string API_KEY = "YOUR_API_KEY_HERE";
    
    if (API_KEY == "YOUR_API_KEY_HERE") {
        std::cout << "Please set your OpenWeatherMap API key in the code.\n";
        std::cout << "Get your free API key at: https://openweathermap.org/api\n";
        return 1;
    }
    
    WeatherApp app(API_KEY);
    
    std::string cityName;
    std::cout << "Weather CLI App - Stage 1\n";
    std::cout << "=========================\n";
    std::cout << "Enter city name: ";
    std::getline(std::cin, cityName);
    
    if (!cityName.empty()) {
        app.fetchWeather(cityName);
    } else {
        std::cout << "No city name provided.\n";
    }
    
    return 0;
}