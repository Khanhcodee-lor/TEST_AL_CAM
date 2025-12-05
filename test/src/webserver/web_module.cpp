#include "web_module.h"
#include "plant_doctor.h"

httpd_handle_t camera_httpd = NULL;
PlantDoctor doctor;

const char index_html[] = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32-S3 AI DOCTOR</title>
  <style>
    body { text-align:center; font-family: Arial, sans-serif; background-color: #f0f2f5; padding:20px; }
    #container { max-width: 600px; margin: auto; background: white; padding: 20px; border-radius: 15px; box-shadow: 0 4px 10px rgba(0,0,0,0.1); }
    img { width: 100%; border-radius: 10px; margin-bottom: 15px; border: 2px solid #ddd; min-height: 200px; background: #eee;}
    .btn { border: none; color: white; padding: 12px 25px; font-size: 16px; cursor: pointer; border-radius: 8px; font-weight: bold; margin: 5px; width: 100%; }
    .btn-green { background-color: #2e7d32; }
    .btn:disabled { background-color: #ccc; cursor: not-allowed; }
    #result-box { margin-top: 15px; padding: 15px; background: #e8f5e9; border-radius: 8px; display: none; text-align: left; }
    .res-label { font-size: 22px; font-weight: bold; color: #1b5e20; margin: 0; }
    .res-score { color: #555; font-size: 14px; }
  </style>
</head>
<body>
  <div id="container">
    <h2>🌿 BÁC SĨ CÂY TRỒNG AI</h2>
    <img src="" id="photo" alt="Ảnh chụp sẽ hiện ở đây">
    
    <div id="result-box">
      <p class="res-label" id="ai-label">...</p>
      <p class="res-score" id="ai-score">...</p>
    </div>

    <button id="btn-cap" class="btn btn-green" onclick="capturePhoto()">📸 CHỤP & KHÁM BỆNH</button>
    <p id="status" style="color:#666"></p>
  </div>

  <script>
    function capturePhoto() {
      var btn = document.getElementById("btn-cap");
      var img = document.getElementById("photo");
      var st = document.getElementById("status");
      var resBox = document.getElementById("result-box");
      
      btn.disabled = true;
      st.innerHTML = "Đang chụp và phân tích AI...";
      resBox.style.display = "none";

      var xhr = new XMLHttpRequest();
      xhr.open('GET', '/capture', true);
      xhr.responseType = "blob"; 
      
      xhr.onload = function() {
        if (this.status === 200) {
          // 1. Hiển thị ảnh
          var url = URL.createObjectURL(this.response);
          img.src = url;
          
          // 2. Đọc kết quả AI từ Header trả về
          var label = this.getResponseHeader("X-AI-Label");
          var score = this.getResponseHeader("X-AI-Score");
          var fileInfo = this.getResponseHeader("X-File-Name");

          // 3. Hiển thị kết quả
          document.getElementById("ai-label").innerText = label || "Không rõ";
          document.getElementById("ai-score").innerText = "Độ tin cậy: " + (score || "0") + "%";
          st.innerHTML = "Đã lưu: " + (fileInfo || "Memory");
          resBox.style.display = "block";
        } else { 
          alert("Lỗi kết nối!"); 
        }
        btn.disabled = false;
      };
      xhr.send();
    }
  </script>
</body>
</html>)rawliteral";

static esp_err_t index_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, index_html, HTTPD_RESP_USE_STRLEN);
}

// --- HÀM XỬ LÝ CHÍNH: CHỤP -> AI -> LƯU -> TRẢ VỀ ---
static esp_err_t capture_handler(httpd_req_t *req)
{
    // 1. Kiểm tra Camera
    if (init_camera() != ESP_OK)
    {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // ... (Giữ nguyên phần chỉnh camera settings của bạn nếu muốn) ...
    // sensor_t *s = esp_camera_sensor_get(); ...

    // Xả buffer cũ
    camera_fb_t *fb = NULL;
    esp_camera_fb_return(esp_camera_fb_get());

    // 2. Chụp ảnh mới
    fb = esp_camera_fb_get();
    if (!fb)
    {
        deep_sleep_camera();
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // 3. GỌI AI PHÂN TÍCH
    // Đây là bước quan trọng nhất!
    Diagnosis result = doctor.diagnose(fb);

    // In ra Serial để debug
    Serial.printf("AI Result: %s (%.1f%%)\n", result.label, result.score);

    // 4. Lưu vào thẻ nhớ (nếu có)
    // Lưu ý: Cần include "sd_module.h" ở đầu file nếu muốn dùng hàm save_photo_to_sd
    // String savedName = save_photo_to_sd(fb);
    String savedName = "Not_Saved_SD"; // Tạm thời để string này nếu chưa gắn thẻ

    // 5. Trả kết quả về Web
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");

    // Gửi thông tin AI qua Header cho JavaScript đọc
    httpd_resp_set_hdr(req, "X-AI-Label", result.label);
    httpd_resp_set_hdr(req, "X-AI-Score", String(result.score, 1).c_str());
    httpd_resp_set_hdr(req, "X-File-Name", savedName.c_str());

    esp_err_t res = httpd_resp_send(req, (const char *)fb->buf, fb->len);

    esp_camera_fb_return(fb);
    // deep_sleep_camera(); // Khoan hãy sleep vội nếu muốn chụp liên tục nhanh hơn
    return res;
}

void startCameraServer()
{
    // Khởi động Model AI trước khi mở Server
    if (doctor.begin())
    {
        Serial.println("✅ AI Model Loaded!");
    }
    else
    {
        Serial.println("❌ Failed to load AI Model!");
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;

    // Tăng kích thước stack cho task xử lý request vì AI cần bộ nhớ
    config.stack_size = 8192;

    httpd_uri_t index_uri = {.uri = "/", .method = HTTP_GET, .handler = index_handler, .user_ctx = NULL};
    httpd_uri_t capture_uri = {.uri = "/capture", .method = HTTP_GET, .handler = capture_handler, .user_ctx = NULL};

    if (httpd_start(&camera_httpd, &config) == ESP_OK)
    {
        httpd_register_uri_handler(camera_httpd, &index_uri);
        httpd_register_uri_handler(camera_httpd, &capture_uri);
    }
}