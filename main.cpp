#include <iostream>
#include <string>
#include <algorithm>
#include "WeatherApp.h"  // Your WeatherApp class

void displayWeatherBox(const std::string& city, const WeatherData& data) {
    std::cout << "+-----------------------------+\n";
    std::cout << "| Weather in " << city;
    if(city.length() < 17) std::cout << std::string(17 - city.length(), ' ');
    std::cout << "|\n";
    std::cout << "+-----------------------------+\n";
    std::cout << "| Temp: " << data.temp << " °C";
    if(data.temp.length() < 5) std::cout << std::string(5 - data.temp.length(), ' ');
    std::cout << "|\n";
    std::cout << "| Condition: " << data.description;
    if(data.description.length() < 14) std::cout << std::string(14 - data.description.length(), ' ');
    std::cout << "|\n";
    std::cout << "| Humidity: " << data.humidity << " %";
    if(data.humidity.length() < 5) std::cout << std::string(5 - data.humidity.length(), ' ');
    std::cout << "|\n";
    std::cout << "| Wind: " << data.wind << " m/s";
    if(data.wind.length() < 6) std::cout << std::string(6 - data.wind.length(), ' ');
    std::cout << "|\n";
    std::cout << "+-----------------------------+\n";
}

int main() {
    std::string API_KEY = "e6c8a57f166955b1e4de7b322485fa4e"; 
    WeatherApp app(API_KEY);

    if(!app.isValidApiKey()) {
        std::cout << "Please set a valid OpenWeatherMap API key in the code.\n";
        return 1;
    }

    std::string city;
    while(true) {
        std::cout << "\nWeather CLI App - ASCII Widget\n";
        std::cout << "================================\n";
        std::cout << "Enter city name (or 'quit' to exit): ";
        std::getline(std::cin, city);

        std::string cityLower = city;
        std::transform(cityLower.begin(), cityLower.end(), cityLower.begin(), ::tolower);
        if(cityLower == "quit" || cityLower == "exit" || cityLower == "q") {
            std::cout << "Goodbye!\n";
            break;
        }

        try {
            WeatherData data = app.fetchWeather(city);
            displayWeatherBox(city, data);
        } catch(const std::runtime_error& e) {
            std::cout << "Error: " << e.what() << "\n";
        } catch(const std::invalid_argument& e) {
            std::cout << "Input Error: " << e.what() << "\n";
        }
    }

    return 0;
}
