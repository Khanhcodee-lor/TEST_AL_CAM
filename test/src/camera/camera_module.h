#ifndef CAMERA_MODULE_H
#define CAMERA_MODULE_H

#include "esp_camera.h"
#include "Arduino.h"
#include "camera_pins.h"

esp_err_t init_camera();
void deep_sleep_camera();

#endif