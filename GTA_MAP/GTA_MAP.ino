/*
   The Code is Written By Vishal Soni (Youtube: ElectroDonut)
   Modified for step-controlled GIF playback
*/

#include <freertos/FreeRTOS.h>
#include <freertos/timers.h>

#include "images/gta_map.h"
#include <TFT_eSPI.h>
#include <QMI8658.h>

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite gif_sprite = TFT_eSprite(&tft);

QMI8658 imu;

// ================= SETTINGS =================

// Sensitivity adjustment
// LOWER value = more sensitive
// HIGHER value = less sensitive
float STEP_SENSITIVITY = 60;

// Minimum delay between frame changes
int MIN_FRAME_INTERVAL = 25;

// ============================================

int currentFrame = 0;
unsigned long lastFrameTime = 0;

void setup() {

  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  Serial.begin(115200);

  imu_init();

  gif_sprite.createSprite(240, 240);
  gif_sprite.setSwapBytes(true);

  drawFrame(currentFrame);
}

// Previous values
float prevMagnitude = 0;

void loop() {

  QMI8658_Data sensorData;
  imu.readSensorData(sensorData);

  float ax = sensorData.accelX;
  float ay = sensorData.accelY;
  float az = sensorData.accelZ;

  // Total acceleration magnitude
  float magnitude = sqrt(ax * ax + ay * ay + az * az);

  // Detect sudden change only
  float delta = abs(magnitude - prevMagnitude);

  prevMagnitude = magnitude;

  // Debug monitor
  Serial.println(delta);

  // Step / shake detection
  if (delta > STEP_SENSITIVITY) {

    unsigned long now = millis();

    if (now - lastFrameTime > MIN_FRAME_INTERVAL) {

      // Increase frame
      currentFrame++;

      // Restart GIF after last frame
      if (currentFrame >= gta_map_allArray_LEN) {
        currentFrame = 0;
      }

      drawFrame(currentFrame);

      lastFrameTime = now;
    }
  }
}

// ============================================

void drawFrame(int frameIndex) {

  gif_sprite.fillSprite(TFT_BLACK);

  gif_sprite.pushImage(
    0,
    0,
    240,
    240,
    gta_map_allArray[frameIndex]);

  gif_sprite.pushSprite(0, 0);
}

// ============================================

void imu_init() {

  Serial.println("Initializing sensor...");

  bool success = imu.begin(6, 7);

  if (!success) {

    Serial.println("Failed to initialize QMI8658!");

    while (1) {
      delay(1000);
    }
  }

  Serial.println("QMI8658 initialized!");

  imu.setAccelRange(QMI8658_ACCEL_RANGE_8G);
  imu.setAccelODR(QMI8658_ACCEL_ODR_1000HZ);

  imu.setGyroRange(QMI8658_GYRO_RANGE_512DPS);
  imu.setGyroODR(QMI8658_GYRO_ODR_1000HZ);

  imu.setAccelUnit_mg(true);
  imu.setGyroUnit_dps(true);

  imu.enableSensors(
    QMI8658_ENABLE_ACCEL | QMI8658_ENABLE_GYRO);

  delay(100);
}