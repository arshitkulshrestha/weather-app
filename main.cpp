#include <iostream>
#include <string>
#include <memory>       // For std::unique_ptr
#include <stdexcept>    // For std::runtime_error
#include <curl/curl.h>  // For making HTTP requests
#include "pugixml.hpp" // For parsing XML

/**
 * @struct WeatherData
 * @brief A plain data structure to hold the weather information
 * we parse from the XML.
 */
struct WeatherData {
    std::string locationName;
    std::string region;
    std::string country;
    std::string lastUpdated;
    double tempC = 0.0;
    double tempF = 0.0;
    std::string conditionText;
    int humidity = 0;
    double windKph = 0.0;
    double aqi_co = 0.0;
    double aqi_no2 = 0.0;
    double aqi_o3 = 0.0;
};

/**
 * @class WeatherApiClient
 * @brief Manages fetching and parsing weather data from the weatherapi.com service.
 *
 * This class encapsulates all the logic for:
 * 1. Initializing and cleaning up cURL.
 * 2. Building the request URL.
 * 3. Performing the HTTP GET request.
 * 4. Parsing the resulting XML response.
 */
class WeatherApiClient {
private:
    std::string m_apiKey;
    std::string m_baseUrl = "https://api.weatherapi.com/v1/current.xml";

    /**
     * @brief A static callback function for libcurl to write received data
     * into a std::string.
     */
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        // Appends the data from 'contents' to the std::string pointed to by 'userp'
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

    /**
     * @brief Performs the actual HTTP GET request using libcurl.
     * @param url The full URL to fetch.
     * @return The raw string response (XML or an error message).
     */
    std::string fetchData(const std::string& url) {
        CURL* curl = curl_easy_init();
        std::string readBuffer;

        if (!curl) {
            throw std::runtime_error("Failed to initialize cURL");
        }

        // Set the URL
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        // Set the write callback function
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        // Set the data pointer for the callback (our string buffer)
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        // Perform the request
        CURLcode res = curl_easy_perform(curl);

        // Check for HTTP response code
        long http_code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

        // Cleanup
        curl_easy_cleanup(curl);

        if (res != CURLE_OK) {
            // cURL-level error
            throw std::runtime_error("curl_easy_perform() failed: " + std::string(curl_easy_strerror(res)));
        }

        if (http_code != 200) {
            // HTTP-level error (e.g., 404, 403)
            // The readBuffer often contains a descriptive error XML from the API
            throw std::runtime_error("HTTP request failed with code " + std::to_string(http_code) + ". Response: " + readBuffer);
        }

        return readBuffer;
    }

    /**
     * @brief Parses the XML string response into a WeatherData struct.
     * @param xmlString The raw XML string from the API.
     * @return A WeatherData struct filled with information.
     */
    WeatherData parseXml(const std::string& xmlString) {
        pugi::xml_document doc;
        pugi::xml_parse_result result = doc.load_string(xmlString.c_str());

        if (!result) {
            throw std::runtime_error("Failed to parse XML: " + std::string(result.description()));
        }

        // Check for API-level error (e.g., invalid city)
        pugi::xml_node errorNode = doc.child("error");
        if (errorNode) {
            throw std::runtime_error("API Error: " + std::string(errorNode.child_value("message")));
        }

        pugi::xml_node root = doc.child("root");
        if (!root) {
            throw std::runtime_error("Invalid XML structure: <root> node not found.");
        }

        WeatherData data;
        pugi::xml_node location = root.child("location");
        pugi::xml_node current = root.child("current");
        pugi::xml_node aqi = current.child("air_quality");

        // Use helper to safely extract values
        data.locationName = location.child_value("name");
        data.region = location.child_value("region");
        data.country = location.child_value("country");
        data.lastUpdated = current.child_value("last_updated");
        data.conditionText = current.child("condition").child_value("text");

        // Safely parse numeric values
        try {
            data.tempC = std::stod(current.child_value("temp_c"));
            data.tempF = std::stod(current.child_value("temp_f"));
            data.humidity = std::stoi(current.child_value("humidity"));
            data.windKph = std::stod(current.child_value("wind_kph"));
            data.aqi_co = std::stod(aqi.child_value("co"));
            data.aqi_no2 = std::stod(aqi.child_value("no2"));
            data.aqi_o3 = std::stod(aqi.child_value("o3"));
        } catch (const std::invalid_argument& e) {
            // This can happen if a field is empty or not a number
            std::cerr << "Warning: could not parse a numeric value. " << e.what() << std::endl;
        } catch (const std::out_of_range& e) {
            std::cerr << "Warning: numeric value out of range. " << e.what() << std::endl;
        }

        return data;
    }

public:
    /**
     * @brief Constructor: Initializes the API client with a key.
     * @param apiKey Your weatherapi.com API key.
     */
    explicit WeatherApiClient(std::string apiKey) : m_apiKey(std::move(apiKey)) {
        // Initialize libcurl globally
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }

    /**
     * @brief Destructor: Cleans up libcurl.
     */
    ~WeatherApiClient() {
        // Cleanup libcurl globally
        curl_global_cleanup();
    }

    // Delete copy constructor and assignment operator for simplicity
    WeatherApiClient(const WeatherApiClient&) = delete;
    WeatherApiClient& operator=(const WeatherApiClient&) = delete;

    /**
     * @brief The main public method to get weather for a city.
     * @param city The name of the city (e.g., "London", "New York").
     * @return A WeatherData struct.
     */
    WeatherData getCurrentWeather(const std::string& city) {
        // Build the full URL
        // We must URL-encode the city name to handle spaces, etc.
        CURL* curl = curl_easy_init();
        char* encodedCity = curl_easy_escape(curl, city.c_str(), city.length());
        std::string url = m_baseUrl + "?key=" + m_apiKey + "&q=" + std::string(encodedCity) + "&aqi=yes";
        curl_free(encodedCity); // Don't forget to free the encoded string
        curl_easy_cleanup(curl); // Cleanup the handle used for encoding

        // Fetch and parse
        std::string xmlResponse = fetchData(url);
        return parseXml(xmlResponse);
    }
};

/**
 * @brief Helper function to print the weather data to the console.
 */
void displayWeather(const WeatherData& data) {
    std::cout << "----------------------------------------\n";
    std::cout << "Weather for " << data.locationName << ", "
              << data.region << ", " << data.country << "\n";
    std::cout << "Last updated: " << data.lastUpdated << "\n";
    std::cout << "----------------------------------------\n";
    std::cout << "Temperature: " << data.tempC << "°C / " << data.tempF << "°F\n";
    std::cout << "Condition:   " << data.conditionText << "\n";
    std::cout << "Humidity:    " << data.humidity << "%\n";
    std::cout << "Wind:        " << data.windKph << " kph\n";
    std::cout << "\n--- Air Quality ---\n";
    std::cout << "CO:  " << data.aqi_co << "\n";
    std::cout << "NO2: " << data.aqi_no2 << "\n";
    std::cout << "O3:  " << data.aqi_o3 << "\n";
    std::cout << "----------------------------------------\n";
}

/**
 * @brief Main entry point of the application.
 */
int main() {
    // API key provided in your request
    std::string apiKey = "a530ae83c04c4f57947202848252310";

    try {
        // 1. Create the client object
        WeatherApiClient client(apiKey);
        std::string city;

        // 2. Prompt user for a city
        std::cout << "Enter city name (e.g., London, Paris, New York): ";
        std::getline(std::cin, city);

        if (city.empty()) {
            std::cout << "No city entered. Exiting." << std::endl;
            return 1;
        }

        // 3. Get and display weather
        std::cout << "Fetching weather for " << city << "..." << std::endl;
        WeatherData data = client.getCurrentWeather(city);
        displayWeather(data);

    } catch (const std::exception& e) {
        // Catch any errors thrown during fetch or parse
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
