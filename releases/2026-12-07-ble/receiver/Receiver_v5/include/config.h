#pragma once
#include <stdint.h>


constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";
constexpr char MQTT_HOST[] = "192.0.2.1";
constexpr uint16_t MQTT_PORT = 1883;
constexpr char MQTT_USER[] = "";
constexpr char MQTT_PASSWORD[] = "";


constexpr bool AMBIENT_ENABLED = false;

constexpr int MATRIX_ROTATION = 0;
static_assert(MATRIX_ROTATION == 0 || MATRIX_ROTATION == 2, "Matrix rotation must be 0 or 2");


constexpr bool TOUCH_CONFIRM_ENABLED = false;
constexpr unsigned TOUCH_CONFIRM_THRESHOLD = 10;
