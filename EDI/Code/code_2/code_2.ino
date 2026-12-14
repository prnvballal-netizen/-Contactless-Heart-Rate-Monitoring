#include "arduinoFFT.h"

#define SAMPLES 256             // Must be a power of 2
#define SAMPLING_FREQUENCY 30   // 30 Hz (30 FPS from ESP32-CAM)

double vReal[SAMPLES];
double vImag[SAMPLES];
int sampleIndex = 0;

ArduinoFFT<double> FFT = ArduinoFFT<double>(vReal, vImag, SAMPLES, SAMPLING_FREQUENCY);

void setup() {
  Serial.begin(115200);
  // Read Serial2 input from ESP32-CAM on G16 (RX2)
  Serial2.begin(115200, SERIAL_8N1, 16, 17);

  Serial.println("\nStandard ESP32 DevKit: rPPG Signal Processor Active");
}

void loop() {
  if (Serial2.available()) {
    String input = Serial2.readStringUntil('\n');
    if (input.startsWith("S:")) {
      float sample = input.substring(2).toFloat();

      vReal[sampleIndex] = sample;
      vImag[sampleIndex] = 0.0;
      sampleIndex++;

      // When 256 samples are collected (~8.5 seconds of video)
      if (sampleIndex >= SAMPLES) {
        // Remove DC component
        double mean = 0;
        for (int i = 0; i < SAMPLES; i++) mean += vReal[i];
        mean /= SAMPLES;
        for (int i = 0; i < SAMPLES; i++) vReal[i] -= mean;

        // Apply Hamming Window and Compute FFT
        FFT.windowing(FFTWindow::Hamming, FFTDirection::Forward);
        FFT.compute(FFTDirection::Forward);
        FFT.complexToMagnitude();

        // Search for peak frequency in physiological range (0.7 Hz to 3.5 Hz = 42 to 210 BPM)
        double peakFreq = 0;
        double maxMag = 0;

        for (int i = 6; i < 30; i++) { // Bins corresponding to ~42-210 BPM
          if (vReal[i] > maxMag) {
            maxMag = vReal[i];
            peakFreq = (i * SAMPLING_FREQUENCY) / (double)SAMPLES;
          }
        }

        float heartRateBPM = peakFreq * 60.0;

        Serial.println("=================================");
        Serial.printf("Calculated Heart Rate: %.1f BPM\n", heartRateBPM);
        Serial.println("=================================");

        // Shift buffer by 30 samples (~1 second sliding window)
        for (int i = 0; i < SAMPLES - 30; i++) {
          vReal[i] = vReal[i + 30];
        }
        sampleIndex = SAMPLES - 30;
      }
    }
  }
}