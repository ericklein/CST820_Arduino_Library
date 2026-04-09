/**
 * @file CST820_Helper.h
 * @brief Higher-level touch session and gesture helper for the CST820 driver.
 *
 * This helper builds on top of the low-level CST820 driver and provides:
 * - Touch session tracking
 * - One event per touch session on release
 * - Tap and long-press detection
 * - Swipe detection in four directions
 * - Optional raw-to-screen coordinate rotation mapping
 *
 * This file intentionally keeps higher-level behavior out of the core CST820
 * driver so the low-level library remains simple and hardware-focused.
 */

#ifndef _CST820_HELPER_H
#define _CST820_HELPER_H

#include <Arduino.h>
#include "CST820.h"

/**
 * @brief A mapped touch point in screen coordinates.
 */
struct CST820TouchPoint
{
    uint16_t x;    /**< X coordinate in display space. */
    uint16_t y;    /**< Y coordinate in display space. */
    bool touched;  /**< True if a touch is currently active. */
};

/**
 * @brief High-level touch event types generated on touch release.
 */
enum class CST820TouchEventType
{
    None,        /**< No completed touch session. */
    Tap,         /**< Short press with little movement. */
    LongPress,   /**< Long press with little movement. */
    SwipeLeft,   /**< Swipe ended left of its start point. */
    SwipeRight,  /**< Swipe ended right of its start point. */
    SwipeUp,     /**< Swipe ended above its start point. */
    SwipeDown    /**< Swipe ended below its start point. */
};

/**
 * @brief One completed touch session, emitted on release.
 */
struct CST820TouchEvent
{
    bool valid = false;                         /**< True when an event has completed. */
    CST820TouchEventType type = CST820TouchEventType::None; /**< Classified event type. */
    CST820TouchPoint start{0, 0, false};       /**< First mapped point in the session. */
    CST820TouchPoint end{0, 0, false};         /**< Last mapped point before release. */
    uint32_t durationMs = 0;                   /**< Touch duration in milliseconds. */
};

/**
 * @class CST820Helper
 * @brief Optional high-level helper for CST820 touch sessions and gestures.
 */
class CST820Helper
{
public:
    /**
     * @brief Construct a helper bound to an existing CST820 driver instance.
     *
     * @param touch Reference to an initialized CST820 object.
     */
    explicit CST820Helper(CST820& touch);

    /**
     * @brief Poll the touch controller and return a completed event on release.
     *
     * This method:
     * - Calls the underlying CST820 driver for raw touch data
     * - Maps raw coordinates into display coordinates
     * - Tracks touch start and touch end
     * - Returns one classified event per completed touch session
     *
     * @param screenWidth Display width in pixels.
     * @param screenHeight Display height in pixels.
     * @param rotation Display rotation value (0..3).
     *
     * @return A completed event when the touch session ends; otherwise an
     * invalid event with @c valid == false.
     */
    CST820TouchEvent poll(uint16_t screenWidth,
                          uint16_t screenHeight,
                          uint8_t rotation);

    /**
     * @brief Set raw touch calibration bounds.
     *
     * Use this only if the raw CST820 touch range does not already span the
     * expected panel dimensions.
     *
     * @param rawMinX Minimum raw X value.
     * @param rawMaxX Maximum raw X value.
     * @param rawMinY Minimum raw Y value.
     * @param rawMaxY Maximum raw Y value.
     */
    void setCalibration(uint16_t rawMinX,
                        uint16_t rawMaxX,
                        uint16_t rawMinY,
                        uint16_t rawMaxY);

    /**
     * @brief Configure gesture/tap classification thresholds.
     *
     * @param tapMoveThreshold Maximum motion in both axes for a tap or long press.
     * @param swipeThreshold Minimum dominant-axis motion required for a swipe.
     * @param longPressMs Minimum press duration for a long press.
     */
    void setThresholds(uint16_t tapMoveThreshold,
                       uint16_t swipeThreshold,
                       uint32_t longPressMs);

    /**
     * @brief Convert a touch event type to a human-readable string.
     *
     * @param type Event type to convert.
     * @return Constant string name for the event type.
     */
    static const char* eventName(CST820TouchEventType type);

private:
    CST820& _touch;
    bool _active = false;
    uint32_t _startMs = 0;
    CST820TouchPoint _start{0, 0, false};
    CST820TouchPoint _last{0, 0, false};

    uint16_t _rawMinX = 0;
    uint16_t _rawMaxX = 239;
    uint16_t _rawMinY = 0;
    uint16_t _rawMaxY = 319;

    uint16_t _tapMoveThreshold = 12;
    uint16_t _swipeThreshold = 40;
    uint32_t _longPressMs = 600;

    CST820TouchPoint readMappedTouch(uint16_t screenWidth,
                                     uint16_t screenHeight,
                                     uint8_t rotation);

    static uint16_t mapAndClamp(uint16_t value,
                                uint16_t inMin,
                                uint16_t inMax,
                                uint16_t outMin,
                                uint16_t outMax);

    static uint16_t absDiff(uint16_t a, uint16_t b);

    CST820TouchEventType classify(const CST820TouchPoint& start,
                                  const CST820TouchPoint& end,
                                  uint32_t durationMs) const;
};

#endif
