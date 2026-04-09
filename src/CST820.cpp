/**
 * @file CST820.cpp
 * @brief Implementation of a minimal I2C driver for the CST820 touch controller.
 */

#include "CST820.h"

/**
 * @brief Construct a CST820 driver instance with the selected pins.
 *
 * @param sda_pin I2C SDA pin, or -1 to use the platform default.
 * @param scl_pin I2C SCL pin, or -1 to use the platform default.
 * @param rst_pin Optional reset pin, or -1 if unused.
 * @param int_pin Optional interrupt pin, or -1 if unused.
 */
CST820::CST820(int8_t sda_pin, int8_t scl_pin, int8_t rst_pin, int8_t int_pin)
    : _sda(sda_pin), _scl(scl_pin), _rst(rst_pin), _int(int_pin)
{
}

/**
 * @brief Initialize the CST820 and configure the I2C interface.
 *
 * Startup behavior:
 * - Start Wire on either explicit or default SDA/SCL pins
 * - Apply a Wire timeout to reduce the chance of long stalls
 * - Use a conservative 100 kHz I2C clock
 * - Pulse the RST pin, if provided
 * - Write 0xFF to register 0xFE to disable automatic low-power mode
 */
void CST820::begin(void)
{
    if (_sda != -1 && _scl != -1)
    {
        Wire.begin(_sda, _scl);
    }
    else
    {
        Wire.begin();
    }

    Wire.setTimeOut(50);
    Wire.setClock(100000);

    // Leave INT alone. On tested boards, driving it from software caused trouble.
    if (_rst != -1)
    {
        pinMode(_rst, OUTPUT);
        digitalWrite(_rst, LOW);
        delay(10);
        digitalWrite(_rst, HIGH);
        delay(300);
    }

    // Disable automatic low-power mode.
    (void)i2c_write(0xFE, 0xFF);
}

/**
 * @brief Read whether a touch is present and, if so, read raw X/Y coordinates.
 *
 * The CST820 data path used here is:
 * - 0x02: touch-present / finger status
 * - 0x03..0x06: packed X/Y coordinate bytes
 *
 * @param[out] x Pointer that receives the raw X coordinate.
 * @param[out] y Pointer that receives the raw Y coordinate.
 *
 * @retval true Touch is present and coordinates were read successfully.
 * @retval false No touch is present, the pointers are invalid, or an I2C read
 * failed.
 */
bool CST820::getTouch(uint16_t *x, uint16_t *y)
{
    if (x == nullptr || y == nullptr)
    {
        return false;
    }

    *x = 0;
    *y = 0;

    uint8_t finger = 0;
    if (!i2c_read(0x02, finger))
    {
        return false;
    }

    if (finger == 0)
    {
        return false;
    }

    uint8_t data[4] = {0, 0, 0, 0};
    if (!i2c_read_continuous(0x03, data, sizeof(data)))
    {
        return false;
    }

    *x = ((data[0] & 0x0F) << 8) | data[1];
    *y = ((data[2] & 0x0F) << 8) | data[3];

    return true;
}

/**
 * @brief Read a single byte from a CST820 register.
 *
 * This function writes the register address, issues a repeated start, and then
 * reads one byte back from the device.
 *
 * @param[in] addr Register address to read.
 * @param[out] data Reference that receives the returned byte on success.
 *
 * @retval true The transaction succeeded.
 * @retval false The transaction failed.
 */
bool CST820::i2c_read(uint8_t addr, uint8_t &data)
{
    data = 0;

    Wire.beginTransmission(I2C_ADDR_CST820);
    Wire.write(addr);

    if (Wire.endTransmission(false) != 0)
    {
        return false;
    }

    const uint8_t count = Wire.requestFrom((uint8_t)I2C_ADDR_CST820, (uint8_t)1);
    if (count != 1 || !Wire.available())
    {
        while (Wire.available())
        {
            (void)Wire.read();
        }
        return false;
    }

    data = Wire.read();
    return true;
}

/**
 * @brief Read multiple consecutive bytes from the CST820.
 *
 * This function writes the starting register address, issues a repeated start,
 * and then requests @p length bytes.
 *
 * @param[in] addr Starting register address to read.
 * @param[out] data Pointer to the destination buffer.
 * @param[in] length Number of bytes to read.
 *
 * @retval true The requested number of bytes was read successfully.
 * @retval false The transaction failed, the pointer was null, or @p length was 0.
 */
bool CST820::i2c_read_continuous(uint8_t addr, uint8_t *data, uint8_t length)
{
    if (data == nullptr || length == 0)
    {
        return false;
    }

    Wire.beginTransmission(I2C_ADDR_CST820);
    Wire.write(addr);

    if (Wire.endTransmission(false) != 0)
    {
        return false;
    }

    const uint8_t count = Wire.requestFrom((uint8_t)I2C_ADDR_CST820, length);
    if (count != length)
    {
        while (Wire.available())
        {
            (void)Wire.read();
        }
        return false;
    }

    for (uint8_t i = 0; i < length; ++i)
    {
        if (!Wire.available())
        {
            return false;
        }
        data[i] = Wire.read();
    }

    return true;
}

/**
 * @brief Write a single byte to a CST820 register.
 *
 * @param[in] addr Register address to write.
 * @param[in] data Byte value to write.
 *
 * @retval true The write succeeded.
 * @retval false The write failed.
 */
bool CST820::i2c_write(uint8_t addr, uint8_t data)
{
    Wire.beginTransmission(I2C_ADDR_CST820);
    Wire.write(addr);
    Wire.write(data);
    return (Wire.endTransmission(true) == 0);
}
