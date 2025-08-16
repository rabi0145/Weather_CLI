#include <iostream>
#include <string>
#include <cstdlib>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <cstdio>

class WeatherApp {
private:
    std::string apiKey;
    
    // URL encode city name for API request
    std::string urlEncode(const std::string& str) {
        std::string encoded;
        for (char c : str) {
            if (c == ' ') {
                encoded += "%20";
            } else if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                encoded += c;
            } else {
                encoded += c;
            }
        }
        return encoded;
    }
    
    // Execute curl using system() and temp file
    std::string executeCurl(const std::string& url) {
        // Create a temporary file to store curl output
        std::string tempFile = "temp_weather_response.json";
        std::string command = "curl -s --connect-timeout 10 --max-time 30 \"" + url + "\" > " + tempFile;
        
        int result = system(command.c_str());
        
        if (result != 0) {
            // Clean up temp file
            remove(tempFile.c_str());
            throw std::runtime_error("Network request failed - check your internet connection");
        }
        
        // Read response from temp file
        std::ifstream file(tempFile);
        if (!file.is_open()) {
            remove(tempFile.c_str());
            throw std::runtime_error("Failed to read response from server");
        }
        
        std::string response, line;
        while (std::getline(file, line)) {
            response += line;
        }
        file.close();
        
        // Clean up temp file
        remove(tempFile.c_str());
        
        if (response.empty()) {
            throw std::runtime_error("Empty response from server");
        }
        
        return response;
    }
    
    // Validate JSON response
    bool isValidJson(const std::string& json) {
        if (json.empty()) return false;
        
        std::string trimmed = json;
        trimmed.erase(0, trimmed.find_first_not_of(" \t\n\r"));
        trimmed.erase(trimmed.find_last_not_of(" \t\n\r") + 1);
        
        return !trimmed.empty() && trimmed.front() == '{' && trimmed.back() == '}';
    }
    
    // Simple JSON value extractor with error checking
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
                if (json[pos] == '\\') {
                    pos++; // Skip escape character
                    if (pos < json.length()) {
                        value += json[pos];
                    }
                } else {
                    value += json[pos];
                }
                pos++;
            }
        } else {
            // Number or boolean
            while (pos < json.length() && json[pos] != ',' && 
                   json[pos] != '}' && json[pos] != ']' && 
                   json[pos] != ' ' && json[pos] != '\t' && 
                   json[pos] != '\n') {
                value += json[pos];
                pos++;
            }
        }
        
        return value;
    }
    
    // Extract weather description from nested structure
    std::string extractWeatherDescription(const std::string& json) {
        size_t weatherPos = json.find("\"weather\":[");
        if (weatherPos == std::string::npos) return "Unknown";
        
        size_t descPos = json.find("\"description\":", weatherPos);
        if (descPos == std::string::npos) return "Unknown";
        
        std::string desc = extractJsonValue(json.substr(descPos), "description");
        return desc.empty() ? "Unknown" : desc;
    }
    
    // Check for API errors in response
    void checkApiErrors(const std::string& response) {
        std::string cod = extractJsonValue(response, "cod");
        
        if (cod == "404") {
            throw std::runtime_error("City not found. Please check the spelling and try again.");
        } else if (cod == "401") {
            throw std::runtime_error("Invalid API key. Please check your OpenWeatherMap API key.");
        } else if (cod == "429") {
            throw std::runtime_error("API rate limit exceeded. Please try again later.");
        } else if (!cod.empty() && cod != "200") {
            std::string message = extractJsonValue(response, "message");
            if (!message.empty()) {
                throw std::runtime_error("API Error: " + message);
            } else {
                throw std::runtime_error("API Error: Unknown error occurred (Code: " + cod + ")");
            }
        }
    }

public:
    WeatherApp(const std::string& key) : apiKey(key) {}
    
    void fetchWeather(const std::string& cityName) {
        try {
            std::cout << "Fetching weather for " << cityName << "...\n\n";
            
            // Validate input
            if (cityName.empty()) {
                throw std::invalid_argument("City name cannot be empty");
            }
            
            // Construct API URL
            std::string encodedCity = urlEncode(cityName);
            std::string url = "https://api.openweathermap.org/data/2.5/weather?q=" + 
                             encodedCity + "&appid=" + apiKey + "&units=metric";
            
            // Make API request
            std::string response = executeCurl(url);
            
            // Validate JSON response
            if (!isValidJson(response)) {
                throw std::runtime_error("Invalid response format received from weather service");
            }
            
            // Check for API errors
            checkApiErrors(response);
            
            // Parse and display weather data
            displayWeatherData(response, cityName);
            
        } catch (const std::invalid_argument& e) {
            std::cout << "Input Error: " << e.what() << "\n";
        } catch (const std::runtime_error& e) {
            std::cout << "Error: " << e.what() << "\n";
        } catch (...) {
            std::cout << "Error: An unexpected error occurred while fetching weather data.\n";
        }
    }
    
    void displayWeatherData(const std::string& jsonResponse, const std::string& cityName) {
        try {
            std::string temp = extractJsonValue(jsonResponse, "temp");
            std::string humidity = extractJsonValue(jsonResponse, "humidity");
            std::string windSpeed = extractJsonValue(jsonResponse, "speed");
            std::string description = extractWeatherDescription(jsonResponse);
            
            // Validate extracted data
            if (temp.empty()) temp = "N/A";
            if (humidity.empty()) humidity = "N/A";
            if (windSpeed.empty()) windSpeed = "N/A";
            if (description.empty()) description = "Unknown";
            
            std::cout << "=== Weather in " << cityName << " ===\n";
            std::cout << "Temperature: " << temp;
            if (temp != "N/A") std::cout << "°C";
            std::cout << "\n";
            std::cout << "Condition: " << description << "\n";
            std::cout << "Humidity: " << humidity;
            if (humidity != "N/A") std::cout << "%";
            std::cout << "\n";
            std::cout << "Wind Speed: " << windSpeed;
            if (windSpeed != "N/A") std::cout << " m/s";
            std::cout << "\n";
            std::cout << "========================\n";
            
        } catch (...) {
            throw std::runtime_error("Failed to parse weather data");
        }
    }
    
    bool isValidApiKey() const {
        return !apiKey.empty() && apiKey != "YOUR_API_KEY_HERE";
    }
};

int main() {
    // You need to replace this with your actual OpenWeatherMap API key
    std::string API_KEY = "e6c8a57f166955b1e4de7b322485fa4e";
    
    WeatherApp app(API_KEY);
    
    if (!app.isValidApiKey()) {
        std::cout << "=== API Key Required ===\n";
        std::cout << "Please set your OpenWeatherMap API key in the code.\n";
        std::cout << "1. Go to: https://openweathermap.org/api\n";
        std::cout << "2. Sign up for a free account\n";
        std::cout << "3. Generate your API key\n";
        std::cout << "4. Replace 'YOUR_API_KEY_HERE' in the code\n";
        return 1;
    }
    
    std::string cityName;
    
    while (true) {
        std::cout << "\nWeather CLI App - Stage 2 (Windows Compatible)\n";
        std::cout << "==============================================\n";
        std::cout << "Enter city name (or 'quit' to exit): ";
        std::getline(std::cin, cityName);
        
        // Convert to lowercase for comparison
        std::string cityLower = cityName;
        std::transform(cityLower.begin(), cityLower.end(), cityLower.begin(), ::tolower);
        
        if (cityLower == "quit" || cityLower == "exit" || cityLower == "q") {
            std::cout << "Goodbye!\n";
            break;
        }
        
        if (!cityName.empty()) {
            app.fetchWeather(cityName);
        } else {
            std::cout << "Please enter a valid city name.\n";
        }
    }
    
    return 0;
}