#include "plant_doctor.h"
#include <EloquentTinyML.h>
#include "model_data.h"
#include "img_converters.h" // <--- BẮT BUỘC CÓ THƯ VIỆN NÀY
#include "esp_heap_caps.h"  // <--- Để dùng PSRAM

#define IMG_W 96
#define IMG_H 96
#define INPUT_DIMS (IMG_W * IMG_H * 3)
#define OUTPUT_DIMS 3
#define ARENA_SIZE 60 * 1024

// Khởi tạo Model
static Eloquent::TinyML::TfLite<INPUT_DIMS, OUTPUT_DIMS, ARENA_SIZE> ml;

static const char *LABELS[] = {
    "Sau Benh",
    "Vang La",
    "Khoe Manh"};

bool PlantDoctor::begin()
{
    return ml.begin(model_tflite);
}

// Hàm xử lý ảnh: Giải mã JPEG -> RGB888 -> Cắt & Resize -> Normalize
void PlantDoctor::preprocess(camera_fb_t *fb, float *input_buffer)
{
    // 1. Cấp phát bộ nhớ đệm để chứa ảnh sau khi giải mã (RGB888)
    // Ảnh 320x240 RGB chiếm khoảng 230KB. BẮT BUỘC dùng PSRAM (MALLOC_CAP_SPIRAM)
    // Nếu dùng malloc thường sẽ bị lỗi thiếu RAM.
    int src_w = 320; // Kích thước QVGA
    int src_h = 240;

    // Tính kích thước buffer cần thiết: Rộng * Cao * 3 (R,G,B)
    size_t rgb_size = src_w * src_h * 3;
    uint8_t *rgb_buf = (uint8_t *)heap_caps_malloc(rgb_size, MALLOC_CAP_SPIRAM);

    if (!rgb_buf)
    {
        Serial.println("❌ Lỗi: Không đủ PSRAM để giải mã ảnh!");
        return;
    }

    // 2. Giải mã JPEG sang RGB888 dùng hàm chuẩn fmt2rgb888
    // Hàm này chuyển đổi bất kỳ định dạng nào (JPEG, BMP...) sang mảng RGB
    bool converted = fmt2rgb888(fb->buf, fb->len, fb->format, rgb_buf);

    if (!converted)
    {
        Serial.println("❌ Lỗi: Giải mã JPEG thất bại!");
        free(rgb_buf); // Nhớ giải phóng bộ nhớ trước khi return
        return;
    }

    // 3. Resize & Normalize (Lấy mẫu từ ảnh đã giải mã)
    for (int y = 0; y < IMG_H; y++)
    {
        for (int x = 0; x < IMG_W; x++)
        {
            // Tìm vị trí tương ứng trên ảnh gốc 320x240
            int orig_x = x * src_w / IMG_W;
            int orig_y = y * src_h / IMG_H;

            // Lấy index trong mảng RGB888 (mỗi pixel chiếm 3 byte liên tiếp)
            int idx = (orig_y * src_w + orig_x) * 3;

            // Đảm bảo không đọc quá vùng nhớ (an toàn)
            if (idx + 2 < rgb_size)
            {
                // Lấy màu R, G, B
                float r = rgb_buf[idx];
                float g = rgb_buf[idx + 1];
                float b = rgb_buf[idx + 2];

                // Gán vào input AI (Chuẩn hóa về 0.0 - 1.0)
                int input_idx = (y * IMG_W + x) * 3;
                input_buffer[input_idx] = r / 255.0;
                input_buffer[input_idx + 1] = g / 255.0;
                input_buffer[input_idx + 2] = b / 255.0;
            }
        }
    }

    // 4. Quan trọng: Giải phóng bộ nhớ đệm để tránh rò rỉ RAM
    free(rgb_buf);
}

Diagnosis PlantDoctor::diagnose(camera_fb_t *fb)
{
    Diagnosis result;
    result.label = "Loi He Thong";
    result.score = 0.0;

    // Kiểm tra đầu vào
    if (!fb || !fb->buf)
        return result;

    // Cấp phát bộ nhớ cho Input AI (Cũng nên dùng PSRAM hoặc Heap thường nếu đủ)
    float *input = (float *)malloc(INPUT_DIMS * sizeof(float));
    if (!input)
    {
        Serial.println("❌ Lỗi: Không đủ RAM cho Input AI");
        return result;
    }

    float prediction[OUTPUT_DIMS];

    // 1. Chế biến ảnh
    preprocess(fb, input);

    // 2. Dự đoán
    ml.predict(input, prediction);

    // 3. Tìm kết quả lớn nhất
    int best_idx = 0;
    float best_score = 0;
    for (int i = 0; i < OUTPUT_DIMS; i++)
    {
        if (prediction[i] > best_score)
        {
            best_score = prediction[i];
            best_idx = i;
        }
    }

    result.label = LABELS[best_idx];
    result.score = best_score * 100.0;

    free(input); // Giải phóng input sau khi dùng xong
    return result;
}