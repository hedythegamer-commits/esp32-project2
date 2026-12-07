#include "weather_forecast.h"
#include "sensor_handlers.h"

// Pressure history buffer (store last 6 hours of readings)
#define PRESSURE_HISTORY_SIZE 72  // 6 hours at 5-minute intervals
float pressureHistory[PRESSURE_HISTORY_SIZE];
int pressureIndex = 0;
int pressureCount = 0;
unsigned long lastPressureRecord = 0;
const unsigned long PRESSURE_RECORD_INTERVAL = 300000; // 5 minutes (300,000 ms)

// Weather state
WeatherForecast currentForecast = WEATHER_STABLE;
WeatherTrend currentTrend = TREND_STEADY;
float trend1h = 0;
float trend3h = 0;
float trend6h = 0;

void initWeatherForecast() {
    // Initialize pressure history array
    for (int i = 0; i < PRESSURE_HISTORY_SIZE; i++) {
        pressureHistory[i] = 0;
    }
    
    // Get initial pressure reading
    float initialPressure = getPressure();
    for (int i = 0; i < 10; i++) {
        addPressureReading(initialPressure);
    }
    
    Serial.println("Weather forecast system initialized");
}

void addPressureReading(float pressure) {
    // Only record at specified intervals
    if (millis() - lastPressureRecord < PRESSURE_RECORD_INTERVAL && pressureCount > 0) {
        return;
    }
    lastPressureRecord = millis();
    
    // Add to circular buffer
    pressureHistory[pressureIndex] = pressure;
    pressureIndex = (pressureIndex + 1) % PRESSURE_HISTORY_SIZE;
    if (pressureCount < PRESSURE_HISTORY_SIZE) {
        pressureCount++;
    }
    
    // Update trends
    updateWeatherTrend(pressure);
}

float getPressureAtOffset(int minutes) {
    // Calculate index offset (5 minutes per reading)
    int readingsBack = minutes / 5;
    if (readingsBack <= 0 || readingsBack > pressureCount) {
        return 0;
    }
    
    int index = (pressureIndex - readingsBack + PRESSURE_HISTORY_SIZE) % PRESSURE_HISTORY_SIZE;
    return pressureHistory[index];
}

float getPressureTrend1h() {
    float current = getPressure();
    float oneHourAgo = getPressureAtOffset(60);
    if (oneHourAgo == 0) return 0;
    return current - oneHourAgo;
}

float getPressureTrend3h() {
    float current = getPressure();
    float threeHourAgo = getPressureAtOffset(180);
    if (threeHourAgo == 0) return 0;
    return current - threeHourAgo;
}

float getPressureTrend6h() {
    float current = getPressure();
    float sixHourAgo = getPressureAtOffset(360);
    if (sixHourAgo == 0) return 0;
    return current - sixHourAgo;
}

void updateWeatherTrend(float currentPressure) {
    // Calculate trends
    trend1h = getPressureTrend1h();
    trend3h = getPressureTrend3h();
    trend6h = getPressureTrend6h();
    
    // Determine trend based on 3-hour change
    if (abs(trend3h) < 0.5) {
        currentTrend = TREND_STEADY;
    } else if (trend3h > 0) {
        currentTrend = TREND_RISING;
    } else if (trend3h < -1.5) {
        currentTrend = TREND_FALLING_FAST;
    } else {
        currentTrend = TREND_FALLING_SLOW;
    }
    
    // Determine forecast
    if (trend6h < -3.0 && trend1h < -1.0) {
        currentForecast = WEATHER_STORM_APPROACHING;
    } else if (trend3h < -1.5 || trend6h < -2.0) {
        currentForecast = WEATHER_WORSENING_FAST;
    } else if (trend3h < -0.5 || trend6h < -1.0) {
        currentForecast = WEATHER_WORSENING_SLOW;
    } else if (trend3h > 0.5 || trend6h > 1.0) {
        currentForecast = WEATHER_IMPROVING;
    } else {
        currentForecast = WEATHER_STABLE;
    }
}

WeatherForecast getWeatherForecast() {
    return currentForecast;
}

WeatherTrend getWeatherTrend() {
    return currentTrend;
}

String getWeatherDescription() {
    switch(currentForecast) {
        case WEATHER_STABLE:
            return "Stable";
        case WEATHER_IMPROVING:
            return "Improving";
        case WEATHER_WORSENING_SLOW:
            return "Worsening";
        case WEATHER_WORSENING_FAST:
            return "Bad weather soon";
        case WEATHER_STORM_APPROACHING:
            return "Storm approaching!";
        default:
            return "Unknown";
    }
}

String getWeatherIcon() {
    switch(currentForecast) {
        case WEATHER_STABLE:
            return "➡️";
        case WEATHER_IMPROVING:
            return "☀️";
        case WEATHER_WORSENING_SLOW:
            return "☁️";
        case WEATHER_WORSENING_FAST:
            return "🌧️";
        case WEATHER_STORM_APPROACHING:
            return "⛈️";
        default:
            return "?";
    }
}