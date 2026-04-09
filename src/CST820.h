/**
 * @file CST820.h
 * @brief Minimal I2C driver for the Hynitron CST820 capacitive touch controller.
 *
 * This driver provides basic initialization and single-touch coordinate reads
 * for the CST820. It is intentionally limited to touch-presence and X/Y data.
 * Gesture decoding is not included because, on the tested hardware/firmware,
 * the gesture register did not produce reliable runtime gesture values.
 */

#ifndef _CST820_H
#define _CST820_H

#include <Arduino.h>
#include <Wire.h>

/**
 * @brief 7-bit I2C device address for the CST820 touch controller.
 */
#define I2C_ADDR_CST820 0x15

/**
 * @class CST820
 * @brief Basic driver for the CST820 I2C capacitive touch controller.
 *
 * The driver:
 * - Uses a caller-selected TwoWire bus
 * - Optionally initializes that I2C bus
 * - Optionally pulses the RST pin during startup
 * - Disables automatic low-power mode
 * - Reads touch-present status and touch coordinates
 *
 * The preferred pattern is for application code to initialize the desired I2C
 * bus first and then pass that bus to @c begin(). This makes it practical to
 * use the CST820 on one I2C controller while other devices, such as Sensirion
 * sensors, use a different I2C controller.
 */
class CST820
{
public:
    /**
     * @brief Construct a CST820 driver instance.
     *
     * @param sda_pin I2C SDA pin, or -1 to leave bus pin selection to the caller.
     * @param scl_pin I2C SCL pin, or -1 to leave bus pin selection to the caller.
     * @param rst_pin Optional reset pin, or -1 if unused.
     * @param int_pin Optional interrupt pin, or -1 if unused.
     */
    CST820(int8_t sda_pin = -1, int8_t scl_pin = -1, int8_t rst_pin = -1, int8_t int_pin = -1);

    /**
     * @brief Initialize the CST820 on the selected I2C bus.
     *
     * This overload does not call @c TwoWire::begin(). Use it when application
     * code already owns bus setup.
     *
     * This method:
     * - Stores the selected I2C bus instance
     * - Applies a Wire timeout for robustness
     * - Applies a conservative I2C clock rate
     * - Optionally performs a hardware reset
     * - Writes to register 0xFE to disable automatic low-power mode
     *
     * @param wire Pointer to the I2C bus to use. If null, the global @c Wire
     * instance is used.
     *
     * @note This function does not return a status code. If bus communication
     * fails, later touch reads will simply return @c false.
     */
    void begin(TwoWire *wire = &Wire);

    /**
     * @brief Initialize the CST820 and optionally initialize the selected I2C bus.
     *
     * If both SDA and SCL pins were supplied in the constructor, this overload
     * calls @c begin(sda, scl) on the selected bus. Otherwise it calls the
     * bus instance's parameterless @c begin().
     *
     * @param wire Pointer to the I2C bus to use. If null, the global @c Wire
     * instance is used.
     * @param initializeBus If true, initialize the selected bus before using it.
     */
    void begin(TwoWire *wire, bool initializeBus);

    /**
     * @brief Read the current touch state and coordinates.
     *
     * Reads the finger-present/status register and, only if a touch is active,
     * reads the four coordinate bytes.
     *
     * @param[out] x Pointer that receives the raw X coordinate.
     * @param[out] y Pointer that receives the raw Y coordinate.
     *
     * @retval true A touch is currently present and coordinates were read.
     * @retval false No touch is present, the arguments are invalid, or an I2C
     * read failed.
     *
     * @note The returned coordinates are raw controller coordinates. Screen
     * rotation, axis swapping, inversion, and calibration should be handled by
     * application code or by the optional CST820Helper companion class.
     */
    bool getTouch(uint16_t *x, uint16_t *y);

private:
    /**
     * @brief I2C bus used by this CST820 instance.
     */
    TwoWire *_wire;

    /**
     * @brief Configured SDA pin number, or -1 if not specified.
     */
    int8_t _sda;

    /**
     * @brief Configured SCL pin number, or -1 if not specified.
     */
    int8_t _scl;

    /**
     * @brief Optional reset pin number, or -1 if unused.
     */
    int8_t _rst;

    /**
     * @brief Optional interrupt pin number, or -1 if unused.
     */
    int8_t _int;

    /**
     * @brief Read a single byte from a CST820 register.
     *
     * Performs a register-address write followed by a repeated-start read.
     *
     * @param[in] addr Register address to read.
     * @param[out] data Reference that receives the returned byte.
     *
     * @retval true The read succeeded and @p data was updated.
     * @retval false The read failed.
     */
    bool i2c_read(uint8_t addr, uint8_t &data);

    /**
     * @brief Read multiple consecutive bytes starting at a CST820 register.
     *
     * Performs a register-address write followed by a repeated-start read of
     * @p length bytes.
     *
     * @param[in] addr Starting register address to read.
     * @param[out] data Pointer to the destination buffer.
     * @param[in] length Number of bytes to read.
     *
     * @retval true The requested number of bytes was read successfully.
     * @retval false The read failed, the pointer was null, or @p length was 0.
     */
    bool i2c_read_continuous(uint8_t addr, uint8_t *data, uint8_t length);

    /**
     * @brief Write a single byte to a CST820 register.
     *
     * @param[in] addr Register address to write.
     * @param[in] data Byte value to write.
     *
     * @retval true The write succeeded.
     * @retval false The write failed.
     */
    bool i2c_write(uint8_t addr, uint8_t data);
};

#endif
