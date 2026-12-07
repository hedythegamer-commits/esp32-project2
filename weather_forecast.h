#ifndef WEATHER_FORECAST_H
#define WEATHER_FORECAST_H

#include <Arduino.h>

// Weather forecast types
enum WeatherForecast {
    WEATHER_STABLE = 0,
    WEATHER_IMPROVING,
    WEATHER_WORSENING_SLOW,
    WEATHER_WORSENING_FAST,
    WEATHER_STORM_APPROACHING
};

// Weather trend types
enum WeatherTrend {
    TREND_STEADY = 0,
    TREND_RISING,
    TREND_FALLING_SLOW,
    TREND_FALLING_FAST
};

// Function declarations
void initWeatherForecast();
void updateWeatherTrend(float currentPressure);
WeatherForecast getWeatherForecast();
WeatherTrend getWeatherTrend();
String getWeatherDescription();
String getWeatherIcon();
float getPressureTrend1h();
float getPressureTrend3h();
float getPressureTrend6h();
void addPressureReading(float pressure);

#endif