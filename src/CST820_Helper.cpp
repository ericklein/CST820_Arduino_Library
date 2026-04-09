/**
 * @file CST820_Helper.cpp
 * @brief Implementation of the CST820 higher-level touch session helper.
 */

#include "CST820_Helper.h"

CST820Helper::CST820Helper(CST820& touch)
    : _touch(touch)
{
}

void CST820Helper::setCalibration(uint16_t rawMinX,
                                  uint16_t rawMaxX,
                                  uint16_t rawMinY,
                                  uint16_t rawMaxY)
{
    _rawMinX = rawMinX;
    _rawMaxX = rawMaxX;
    _rawMinY = rawMinY;
    _rawMaxY = rawMaxY;
}

void CST820Helper::setThresholds(uint16_t tapMoveThreshold,
                                 uint16_t swipeThreshold,
                                 uint32_t longPressMs)
{
    _tapMoveThreshold = tapMoveThreshold;
    _swipeThreshold = swipeThreshold;
    _longPressMs = longPressMs;
}

CST820TouchEvent CST820Helper::poll(uint16_t screenWidth,
                                    uint16_t screenHeight,
                                    uint8_t rotation)
{
    CST820TouchEvent ev;
    const CST820TouchPoint p = readMappedTouch(screenWidth, screenHeight, rotation);
    const uint32_t nowMs = millis();

    if (p.touched && !_active)
    {
        _active = true;
        _startMs = nowMs;
        _start = p;
        _last = p;
        return ev;
    }

    if (p.touched && _active)
    {
        _last = p;
        return ev;
    }

    if (!p.touched && _active)
    {
        _active = false;

        ev.valid = true;
        ev.start = _start;
        ev.end = _last;
        ev.durationMs = nowMs - _startMs;
        ev.type = classify(_start, _last, ev.durationMs);
        return ev;
    }

    return ev;
}

CST820TouchPoint CST820Helper::readMappedTouch(uint16_t screenWidth,
                                               uint16_t screenHeight,
                                               uint8_t rotation)
{
    uint16_t rawX = 0;
    uint16_t rawY = 0;
    const bool touched = _touch.getTouch(&rawX, &rawY);

    CST820TouchPoint p{};
    p.touched = touched;

    if (!touched)
    {
        return p;
    }

    const uint16_t nativeX = mapAndClamp(rawX, _rawMinX, _rawMaxX, 0, 239);
    const uint16_t nativeY = mapAndClamp(rawY, _rawMinY, _rawMaxY, 0, 319);

    switch (rotation & 3)
    {
        case 0:
            p.x = nativeX;
            p.y = nativeY;
            break;

        case 1:
            p.x = nativeY;
            p.y = 239 - nativeX;
            break;

        case 2:
            p.x = 239 - nativeX;
            p.y = 319 - nativeY;
            break;

        case 3:
            p.x = 319 - nativeY;
            p.y = nativeX;
            break;
    }

    if (p.x >= screenWidth)  p.x = screenWidth - 1;
    if (p.y >= screenHeight) p.y = screenHeight - 1;

    return p;
}

uint16_t CST820Helper::mapAndClamp(uint16_t value,
                                   uint16_t inMin,
                                   uint16_t inMax,
                                   uint16_t outMin,
                                   uint16_t outMax)
{
    const long mapped = map(value, inMin, inMax, outMin, outMax);

    if (mapped < outMin) return outMin;
    if (mapped > outMax) return outMax;
    return static_cast<uint16_t>(mapped);
}

uint16_t CST820Helper::absDiff(uint16_t a, uint16_t b)
{
    return (a > b) ? (a - b) : (b - a);
}

CST820TouchEventType CST820Helper::classify(const CST820TouchPoint& start,
                                            const CST820TouchPoint& end,
                                            uint32_t durationMs) const
{
    const uint16_t dx = absDiff(end.x, start.x);
    const uint16_t dy = absDiff(end.y, start.y);

    if (dx <= _tapMoveThreshold && dy <= _tapMoveThreshold)
    {
        return (durationMs >= _longPressMs)
            ? CST820TouchEventType::LongPress
            : CST820TouchEventType::Tap;
    }

    if (dx >= dy && dx >= _swipeThreshold)
    {
        return (end.x > start.x)
            ? CST820TouchEventType::SwipeRight
            : CST820TouchEventType::SwipeLeft;
    }

    if (dy > dx && dy >= _swipeThreshold)
    {
        return (end.y > start.y)
            ? CST820TouchEventType::SwipeDown
            : CST820TouchEventType::SwipeUp;
    }

    return CST820TouchEventType::None;
}

const char* CST820Helper::eventName(CST820TouchEventType type)
{
    switch (type)
    {
        case CST820TouchEventType::Tap:        return "Tap";
        case CST820TouchEventType::LongPress:  return "LongPress";
        case CST820TouchEventType::SwipeLeft:  return "SwipeLeft";
        case CST820TouchEventType::SwipeRight: return "SwipeRight";
        case CST820TouchEventType::SwipeUp:    return "SwipeUp";
        case CST820TouchEventType::SwipeDown:  return "SwipeDown";
        default:                               return "None";
    }
}
