#include <Arduino.h>

#define FAST_LED 18     // red
#define SLOW_LED 19     // green
#define LOG_LED  21     // yellow

struct State {
  uint32_t fast;
  uint32_t slow;
};

State gState = {0, 0};
SemaphoreHandle_t gStateMutex;
SemaphoreHandle_t gSerialMutex;

void FastLedTask(void *pv) {
  TickType_t last = xTaskGetTickCount();
  bool on = false;
  for (;;) {
    on = !on;
    digitalWrite(FAST_LED, on);
    xSemaphoreTake(gStateMutex, portMAX_DELAY);
    gState.fast++;
    xSemaphoreGive(gStateMutex);
    vTaskDelayUntil(&last, pdMS_TO_TICKS(250));
  }
}

void SlowLedTask(void *pv) {
  TickType_t last = xTaskGetTickCount();
  bool on = false;
  for (;;) {
    on = !on;
    digitalWrite(SLOW_LED, on);
    xSemaphoreTake(gStateMutex, portMAX_DELAY);
    gState.slow++;
    xSemaphoreGive(gStateMutex);
    vTaskDelayUntil(&last, pdMS_TO_TICKS(1000));
  }
}

void LoggerTask(void *pv) {
  TickType_t last = xTaskGetTickCount();
  bool on = false;
  for (;;) {
    on = !on;
    digitalWrite(LOG_LED, on);

    // Copy shared data, then release before the slow Serial print
    xSemaphoreTake(gStateMutex, portMAX_DELAY);
    State copy = gState;
    xSemaphoreGive(gStateMutex);

    xSemaphoreTake(gSerialMutex, portMAX_DELAY);
    Serial.print("t=");
    Serial.print(millis());
    Serial.print(" ms  FAST=");
    Serial.print(copy.fast);
    Serial.print("  SLOW=");
    Serial.print(copy.slow);
    Serial.print("  FreeHeap=");
    Serial.println(ESP.getFreeHeap());
    xSemaphoreGive(gSerialMutex);

    vTaskDelayUntil(&last, pdMS_TO_TICKS(2000));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(FAST_LED, OUTPUT);
  pinMode(SLOW_LED, OUTPUT);
  pinMode(LOG_LED, OUTPUT);
  Serial.println("Starting FreeRTOS...");

  gStateMutex = xSemaphoreCreateMutex();
  gSerialMutex = xSemaphoreCreateMutex();

  if (gStateMutex == NULL || gSerialMutex == NULL ||
      xTaskCreate(FastLedTask, "Fast", 2048, NULL, 3, NULL) != pdPASS ||
      xTaskCreate(SlowLedTask, "Slow", 2048, NULL, 2, NULL) != pdPASS ||
      xTaskCreate(LoggerTask, "Log", 3072, NULL, 1, NULL) != pdPASS) {
    Serial.println("Setup failed: not enough memory");
    while (1) {}
  }

  Serial.println("Tasks created");  // ESP32 scheduler is already running
}

void loop() {}
