/**
 * @file CST820_Helper_Example.ino
 * @brief Example demonstrating CST820 touch input with high-level gesture handling.
 *
 * This example shows how to:
 * - Initialize the CST820 touch controller
 * - Use CST820Helper for session-based touch handling
 * - Receive one event per touch session (on release)
 * - Detect tap, long press, and directional swipe gestures
 * - Display results on a TFT screen using TFT_eSPI
 *
 * Hardware assumptions:
 * - ESP32-based board
 * - CST820 touch controller connected via I2C
 * - TFT display driven by TFT_eSPI
 *
 * Pin configuration (example CYD board):
 * - SDA: GPIO 33
 * - SCL: GPIO 32
 * - RST: GPIO 25
 * - INT: unused (-1)
 */

#include <TFT_eSPI.h>
#include <Wire.h>
#include <CST820.h>
#include <CST820_Helper.h>

/**
 * @brief I2C and control pin assignments.
 */
#define I2C_SDA 33
#define I2C_SCL 32
#define TP_RST  25
#define TP_INT  -1

/**
 * @brief Display rotation setting.
 *
 * Must match the TFT_eSPI rotation value.
 */

/**
 * @brief Dedicated I2C bus instance for the CST820 touch controller.
 */
TwoWire TouchWire(0);

static constexpr uint8_t kRotation = 1;

/**
 * @brief TFT display instance.
 */
TFT_eSPI tft = TFT_eSPI();

/**
 * @brief Low-level CST820 driver instance.
 */
CST820 touch(I2C_SDA, I2C_SCL, TP_RST, TP_INT);

/**
 * @brief High-level touch helper instance.
 *
 * Provides:
 * - One event per touch session (on release)
 * - Gesture classification (tap, swipe, long press)
 */
CST820Helper touchHelper(touch);

/**
 * @brief Arduino setup function.
 *
 * Initializes:
 * - Serial output
 * - Dedicated touch I2C bus
 * - CST820 touch controller
 * - TFT display
 * - Optional calibration and gesture thresholds
 */
void setup()
{
    Serial.begin(115200);
    delay(1000);

    // Initialize dedicated touch I2C bus and bind CST820 to it
    TouchWire.begin(I2C_SDA, I2C_SCL, 400000);
    touch.begin(&TouchWire);
    delay(200);

    // Initialize display
    tft.begin();
    tft.setRotation(kRotation);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_RED);
    tft.setCursor(20, 40);
    tft.print("Ready");

    // Optional: only needed if your raw touch range does not already line up.
    // touchHelper.setCalibration(10, 230, 8, 312);

    // Optional: tune gesture thresholds.
    touchHelper.setThresholds(12, 40, 600);
}

/**
 * @brief Arduino main loop.
 *
 * Polls the touch helper for completed touch events and:
 * - Prints results to Serial
 * - Displays event information on the TFT
 */
void loop()
{
    /**
     * @brief Poll for a completed touch session event.
     *
     * Returns a valid event only when a touch is released.
     */
    CST820TouchEvent ev = touchHelper.poll(tft.width(),
                                           tft.height(),
                                           kRotation);

    if (ev.valid)
    {
        // --- Serial output ---
        Serial.print("Event: ");
        Serial.println(CST820Helper::eventName(ev.type));

        Serial.print("Start: ");
        Serial.print(ev.start.x);
        Serial.print(", ");
        Serial.println(ev.start.y);

        Serial.print("End:   ");
        Serial.print(ev.end.x);
        Serial.print(", ");
        Serial.println(ev.end.y);

        Serial.print("Duration: ");
        Serial.print(ev.durationMs);
        Serial.println(" ms");

        Serial.println();

        // --- Display output ---
        tft.fillScreen(TFT_BLACK);

        tft.setCursor(20, 40);
        tft.print(CST820Helper::eventName(ev.type));

        tft.setCursor(20, 80);
        tft.print("Start ");
        tft.print(ev.start.x);
        tft.print(",");
        tft.print(ev.start.y);

        tft.setCursor(20, 110);
        tft.print("End ");
        tft.print(ev.end.x);
        tft.print(",");
        tft.print(ev.end.y);
    }

    delay(20);
}
