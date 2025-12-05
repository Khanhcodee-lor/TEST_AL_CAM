#ifndef SD_MODULE_H
#define SD_MODULE_H

#include "FS.h"
#include "SD_MMC.h"
#include "esp_camera.h"
#include "Arduino.h"
#include "camera_pins.h"

void init_sd_card();
String save_photo_to_sd(camera_fb_t *fb);
void delete_all_photos();
bool is_sd_ready();

#endif