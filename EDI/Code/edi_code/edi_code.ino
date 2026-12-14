#include "esp_camera.h"
#include <arduinoFFT.h> // Ensure "ArduinoFFT" by Enrique Condes (v2.0+) is installed
#include <math.h>

// ===========================
// AI-Thinker ESP32-CAM Pin Definitions
// ===========================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// ===========================
// rPPG Pipeline Constants
// ===========================
#define SAMPLES 256
#define SAMPLING_FREQ 30.0 // ~30 FPS

// Buffers
float vReal[SAMPLES];
float vImag[SAMPLES];
float pulseBuffer[SAMPLES]; // For CHROM
float greenBuffer[SAMPLES]; // For Green Channel
int sampleIndex = 0;

// CHROM Running Means
float meanX = 0.0;
float meanY = 0.0;

ArduinoFFT<float> FFT = ArduinoFFT<float>(vReal, vImag, SAMPLES, SAMPLING_FREQ);

void setup() {
  Serial.begin(115200);
  Serial.println("Initializing Camera...");

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM; 
  config.pin_sscb_scl = SIOC_GPIO_NUM; 
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_RGB565; 
  config.frame_size = FRAMESIZE_QQVGA;    // 160x120 resolution
  config.jpeg_quality = 12;
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location = CAMERA_FB_IN_PSRAM;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x. Check ribbon cable!\n", err);
    return;
  }
  
  sensor_t * s = esp_camera_sensor_get();
  if (s->id.PID == OV2640_PID) {
    s->set_framesize(s, FRAMESIZE_QQVGA);
    s->set_brightness(s, 1);   // Slightly brighter for better skin detection
    s->set_contrast(s, 1);
  }
  
  Serial.println("Camera initialized successfully. Starting Dual-Algorithm rPPG...");
}

void loop() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return;

  long sumR = 0, sumG = 0, sumB = 0;
  int skinPixelCount = 0;

  // Center ROI Bounding Box (60x60 center region of 160x120)
  int startX = 50, endX = 110;
  int startY = 30, endY = 90;

  uint16_t *pixbuf = (uint16_t *)fb->buf;

  // 1. Skin Segmentation & Spatial Averaging
  for (int y = startY; y < endY; y++) {
    for (int x = startX; x < endX; x++) {
      uint16_t pixel = pixbuf[y * 160 + x];

      // Convert RGB565 to 8-bit RGB
      uint8_t r = ((pixel >> 11) & 0x1F) * 255 / 31;
      uint8_t g = ((pixel >> 5) & 0x3F) * 255 / 63;
      uint8_t b = (pixel & 0x1F) * 255 / 31;

      // YCbCr Skin Segmentation Thresholding
      float cb = 128.0 - 0.168736 * r - 0.331264 * g + 0.5 * b;
      float cr = 128.0 + 0.5 * r - 0.418688 * g - 0.081312 * b;

      if (cb >= 77 && cb <= 127 && cr >= 133 && cr <= 173) {
        sumR += r; sumG += g; sumB += b;
        skinPixelCount++;
      }
    }
  }
  esp_camera_fb_return(fb);
  yield(); // Prevent Watchdog Timer reset during image processing

  // 2. ONLY process if a face/skin is actually detected
  if (skinPixelCount > 10) {
    float avgR = (float)sumR / skinPixelCount;
    float avgG = (float)sumG / skinPixelCount;
    float avgB = (float)sumB / skinPixelCount;

    // Store raw Green signal for comparative analysis
    greenBuffer[sampleIndex] = avgG;

    // CHROM Method
    float X = 3.0 * avgR - 2.0 * avgG;
    float Y = 1.5 * avgR + avgG - 1.5 * avgB;
    
    // Running mean
    meanX = 0.95 * meanX + 0.05 * X;
    meanY = 0.95 * meanY + 0.05 * Y;
    
    float pulseSignal = (meanY > 0.1) ? (X - (meanX / meanY) * Y) : 0.0;
    pulseBuffer[sampleIndex] = pulseSignal;
    sampleIndex++;

    // 3. Process when buffer is full (256 samples = ~8.5 seconds)
    if (sampleIndex >= SAMPLES) {
      sampleIndex = 0; 
      yield(); // Prevent freeze before heavy FFT math

      // ==========================================
      // ALGORITHM 1: CHROM METHOD
      // ==========================================
      for (int i = 0; i < SAMPLES; i++) { vReal[i] = pulseBuffer[i]; vImag[i] = 0.0; }
      FFT.windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
      FFT.compute(FFT_FORWARD);
      FFT.complexToMagnitude();

      int lowIndex = (int)(0.7 * SAMPLES / SAMPLING_FREQ);
      int highIndex = (int)(4.0 * SAMPLES / SAMPLING_FREQ);
      
      float maxMag = 0; int peakIndex = lowIndex; float totalBandPower = 0;
      for (int i = lowIndex; i <= highIndex; i++) {
        float mag = vReal[i]; totalBandPower += (mag * mag);
        if (mag > maxMag) { maxMag = mag; peakIndex = i; }
      }
      float peakFreq = (float)peakIndex * SAMPLING_FREQ / SAMPLES;
      float chrom_hr = peakFreq * 60.0;

      // Calculate SQI
      float purity = (totalBandPower > 0) ? ((maxMag * maxMag) / totalBandPower) : 0.0;
      float meanSig = 0;
      for(int i = 0; i < SAMPLES; i++) meanSig += pulseBuffer[i];
      meanSig /= SAMPLES;

      float num = 0, denSig = 0, denSine = 0;
      for(int i = 0; i < SAMPLES; i++) {
        float sineVal = sin(2.0 * PI * peakFreq * i / SAMPLING_FREQ);
        float dSig = pulseBuffer[i] - meanSig;
        num += dSig * sineVal; denSig += dSig * dSig; denSine += sineVal * sineVal;
      }
      float correlation = (denSig > 0 && denSine > 0) ? num / sqrt(denSig * denSine) : 0;
      if (correlation < 0) correlation = 0; 
      
      float chrom_sqi = ((0.6 * purity) + (0.4 * correlation)) * 1.5; 
      if (chrom_sqi > 1.0) chrom_sqi = 1.0; if (chrom_sqi < 0.0) chrom_sqi = 0.0;

      yield(); // Prevent freeze between the two FFTs

      // ==========================================
      // ALGORITHM 2: GREEN CHANNEL METHOD
      // ==========================================
      for (int i = 0; i < SAMPLES; i++) { vReal[i] = greenBuffer[i]; vImag[i] = 0.0; }
      FFT.windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
      FFT.compute(FFT_FORWARD);
      FFT.complexToMagnitude();

      float green_maxMag = 0; int green_peakIndex = lowIndex;
      for (int i = lowIndex; i <= highIndex; i++) {
        float mag = vReal[i];
        if (mag > green_maxMag) { green_maxMag = mag; green_peakIndex = i; }
      }
      float green_peakFreq = (float)green_peakIndex * SAMPLING_FREQ / SAMPLES;
      float green_hr = green_peakFreq * 60.0;

      // Output ONLY if face was detected
      Serial.printf("CHROM_HR:%.1f,SQI:%.2f | GREEN_HR:%.1f\n", chrom_hr, chrom_sqi, green_hr);
      yield(); // Prevent freeze during Serial printing
    }
  }
  // NO ELSE BLOCK: If skinPixelCount <= 10, the code does nothing and waits silently.
  
  delay(33); // Maintains ~30 FPS
}