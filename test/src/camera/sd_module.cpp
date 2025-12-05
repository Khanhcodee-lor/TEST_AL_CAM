#include "sd_module.h"

static bool sd_card_ok = false;

void init_sd_card()
{
    SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
    if (!SD_MMC.begin("/sdcard", true))
    {
        Serial.println("SD Card Mount Failed");
        sd_card_ok = false;
        return;
    }
    if (SD_MMC.cardType() == CARD_NONE)
    {
        Serial.println("No SD Card attached");
        sd_card_ok = false;
        return;
    }
    Serial.println("SD Card OK");
    sd_card_ok = true;
}

bool is_sd_ready()
{
    return sd_card_ok;
}

String save_photo_to_sd(camera_fb_t *fb)
{
    if (!sd_card_ok)
        return "Lỗi SD";
    int i = 1;
    String path = "";
    while (true)
    {
        path = "/picture" + String(i) + ".jpg";
        if (!SD_MMC.exists(path))
            break;
        i++;
    }
    File file = SD_MMC.open(path.c_str(), FILE_WRITE);
    if (!file)
        return "Lỗi Ghi";
    file.write(fb->buf, fb->len);
    file.close();
    Serial.println("Saved: " + path);
    return path;
}

void delete_all_photos()
{
    if (!sd_card_ok)
        return;
    File root = SD_MMC.open("/");
    if (!root || !root.isDirectory())
        return;

    File file = root.openNextFile();
    while (file)
    {
        String fileName = String(file.name());
        if (fileName.endsWith(".jpg"))
        {
            String path = "/" + fileName;
            SD_MMC.remove(path);
            Serial.println("Deleted: " + path);
        }
        file = root.openNextFile();
    }
}