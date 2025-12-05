#ifndef PLANT_DOCTOR_H
#define PLANT_DOCTOR_H
#include <Arduino.h>
#include "esp_camera.h"

// Kết quả trả về gồm Tên bệnh và Điểm số
struct Diagnosis
{
    const char *label;
    float score;
};

class PlantDoctor
{
public:
    // Hàm khởi động
    bool begin();

    // Hàm khám bệnh (Nhận ảnh từ camera -> Trả về kết quả)
    Diagnosis diagnose(camera_fb_t *fb);

private:
    // Hàm phụ: Thay đổi kích thước ảnh cho vừa miệng AI
    void preprocess(camera_fb_t *fb, float *input_buffer);
};

#endif