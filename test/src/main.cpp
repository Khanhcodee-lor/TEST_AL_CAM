#include <Arduino.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// Include các module mình đã viết
#include "camera_pins.h"
#include "camera_module.h"
#include "sd_module.h"
#include "web_module.h"
#include "wifi_module.h"
#include "plant_doctor.h"

// Cấu hình Wifi
const char *ssid = "TLU_ThuVien";
const char *password = "123456789";

void setup()
{
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // Tắt Brownout detector
    Serial.begin(115200);

    // Tắt XCLK ngay lập tức để camera không nóng
    pinMode(XCLK_GPIO_NUM, OUTPUT);
    digitalWrite(XCLK_GPIO_NUM, LOW);

    // 1. Khởi động Thẻ nhớ
    init_sd_card();

    // 2. Kết nối Wifi
    init_wifi(ssid, password);

    // 3. Khởi động Web Server
    startCameraServer();

    Serial.println("-----------------------------------");
    Serial.print("🚀 SYSTEM READY! Open: http://");
    Serial.println(WiFi.localIP());
    Serial.println("-----------------------------------");
}

void loop()
{
    delay(10000);
}