#include "imu.h"
#include "app.h"
#include "main.h"
#include <stdint.h>
#include <stdio.h>

#define IMU_WHO_AM_I 0x0FU
#define IMU_CTRL1 0x10U
#define IMU_CTRL2 0x11U
#define IMU_CTRL3 0x12U
#define IMU_INT2_CTRL 0x0EU
#define IMU_CTRL8 0x17U
#define IMU_STATUS_REG 0x1EU
#define IMU_OUTZ_L_A 0x28U
#define IMU_MD1_CFG 0x5EU
#define IMU_INT2_DRDY_XL 0x01U
#define IMU_INT1_SLEEP_CHANGE 0x80U
#define IMU_FUNCTIONS_ENABLE 0x50U
#define IMU_INACTIVITY_DUR 0x54U
#define IMU_INACTIVITY_THS 0x55U
#define IMU_WAKE_UP_DUR 0x5CU
#define IMU_WAKE_UP_SRC 0x45U
#define IMU_WHO_AM_I_VALUE 0x71U
#define IMU_SPI_TIMEOUT_MS 100U

#define IMU_ACCEL_CTRL1_ACTIVE 0x06U // 120 Hz
#define IMU_ACCEL_CTRL8_2G 0x00U // +/-2 g
#define IMU_STATUS_XLDA 0x01U
#define IMU_ACCEL_SENSITIVITY_G_PER_LSB (0.000061f)

#define IMU_INACTIVITY_THRESHOLD 0x03U // 23 mg

extern SPI_HandleTypeDef hspi2;
static uint8_t initialized;

static IMU_Status IMU_read_reg(uint8_t reg, uint8_t *value) {
    uint8_t tx[2] = {(uint8_t)(reg | 0x80U), 0x00U};
    uint8_t rx[2] = {0U, 0U};

    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(
        &hspi2, tx, rx, sizeof(tx), IMU_SPI_TIMEOUT_MS);
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);

    if (status != HAL_OK) {
        return IMU_ERROR;
    }
    *value = rx[1];
    return IMU_OK;
}

static IMU_Status IMU_read_regs(uint8_t first_reg, uint8_t *values,
                                uint16_t length) {
    if (values == NULL || length == 0U) {
        return IMU_ERROR;
    }

    uint8_t command = (uint8_t)(first_reg | 0x80U);
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(
        &hspi2, &command, 1U, IMU_SPI_TIMEOUT_MS);
    if (status == HAL_OK) {
        status = HAL_SPI_Receive(&hspi2, values, length, IMU_SPI_TIMEOUT_MS);
    }
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);

    return status == HAL_OK ? IMU_OK : IMU_ERROR;
}

static IMU_Status IMU_write_reg(uint8_t reg, uint8_t value) {
    uint8_t tx[2] = {(uint8_t)(reg & 0x7FU), value};

    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Transmit(
        &hspi2, tx, sizeof(tx), IMU_SPI_TIMEOUT_MS);
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);

    return status == HAL_OK ? IMU_OK : IMU_ERROR;
}

static IMU_Status IMU_configure_interrupts(void) {
    /* no inactivity detection */
    if(RECORDING || REPLAY) {
        if(IMU_write_reg(IMU_INT2_CTRL, IMU_INT2_DRDY_XL) != IMU_OK) {
            return IMU_ERROR;
        }
        return IMU_OK;
    }
    if (IMU_write_reg(IMU_INT2_CTRL, IMU_INT2_DRDY_XL) != IMU_OK ||
        IMU_write_reg(IMU_INACTIVITY_DUR, 0x04U) != IMU_OK ||
        IMU_write_reg(IMU_INACTIVITY_THS, IMU_INACTIVITY_THRESHOLD) != IMU_OK ||
        IMU_write_reg(IMU_WAKE_UP_DUR, 0x00U) != IMU_OK ||
        IMU_write_reg(IMU_FUNCTIONS_ENABLE, 0x83U) != IMU_OK ||
        IMU_write_reg(IMU_MD1_CFG, IMU_INT1_SLEEP_CHANGE) != IMU_OK) {
        return IMU_ERROR;
    }
    if (IMU_write_reg(IMU_WAKE_UP_DUR, 0x01U) != IMU_OK) {
        return IMU_ERROR;
    }
    return IMU_OK;
}

static IMU_Status IMU_reset() {
    if (IMU_write_reg(IMU_CTRL3, 0x01U) != IMU_OK) {
        return IMU_ERROR;
    }
    uint32_t start = HAL_GetTick();
    uint8_t value;
    do {
        if (IMU_read_reg(IMU_CTRL3, &value) != IMU_OK) {
            return IMU_ERROR;
        }
        if ((value & 0x01U) == 0U) {
            break;
        }
    } while ((HAL_GetTick() - start) < IMU_SPI_TIMEOUT_MS);
    if ((value & 0x01U) != 0U) {
        return IMU_ERROR;
    }
    return IMU_OK;
}

static IMU_Status IMU_set_active_mode() {
    if (!initialized) {
        return IMU_ERROR;
    }

    if (IMU_write_reg(IMU_CTRL1, 0x00U) != IMU_OK ||
        IMU_write_reg(IMU_CTRL2, 0x00U) != IMU_OK ||
        IMU_write_reg(IMU_CTRL8, IMU_ACCEL_CTRL8_2G) != IMU_OK ||
        IMU_write_reg(IMU_CTRL1, IMU_ACCEL_CTRL1_ACTIVE) != IMU_OK) {
        return IMU_ERROR;
    }
    return IMU_OK;
}

IMU_Status IMU_Init(void) {
    uint8_t value;
    initialized = 0U;

    if (IMU_read_reg(IMU_WHO_AM_I, &value) != IMU_OK ||
        value != IMU_WHO_AM_I_VALUE) {
        return IMU_ERROR;
    }

    if (IMU_reset() != IMU_OK) return IMU_ERROR;

    /* BDU, IF_INC */
    if (IMU_write_reg(IMU_CTRL3, 0x44U) != IMU_OK) {
        return IMU_ERROR;
    }

    initialized = 1U;
    if (IMU_set_active_mode() != IMU_OK ||
        IMU_configure_interrupts() != IMU_OK) {
        initialized = 0U;
        return IMU_ERROR;
    }
    return IMU_OK;
}

IMU_Status IMU_get_state(IMU_Mode *mode)
{
    uint8_t source;

    if (!initialized || mode == NULL ||
        IMU_read_reg(IMU_WAKE_UP_SRC, &source) != IMU_OK) {
        return IMU_ERROR;
    }

    *mode = ((source >> 4) & 0x01U)
        ? IMU_MODE_LOW_POWER
        : IMU_MODE_ACTIVE;
    return IMU_OK;
}

IMU_Status IMU_read_acceleration(AccSample *raw) {
    uint8_t status;
    uint8_t data[6];

    if (!initialized || raw == NULL) {
        return IMU_ERROR;
    }

    if (IMU_read_reg(IMU_STATUS_REG, &status) != IMU_OK) {
        return IMU_ERROR;
    }
    if ((status & IMU_STATUS_XLDA) == 0U) {
        return IMU_ERROR;
    }

    if (IMU_read_regs(IMU_OUTZ_L_A, data, sizeof(data)) != IMU_OK) {
        return IMU_ERROR;
    }

    /* register order: Z, Y, X */
    int16_t z = (int16_t)((uint16_t)data[1] << 8 | data[0]);
    int16_t y = (int16_t)((uint16_t)data[3] << 8 | data[2]);
    int16_t x = (int16_t)((uint16_t)data[5] << 8 | data[4]);

    raw->acc_x = (float)x * IMU_ACCEL_SENSITIVITY_G_PER_LSB;
    raw->acc_y = (float)y * IMU_ACCEL_SENSITIVITY_G_PER_LSB;
    raw->acc_z = (float)z * IMU_ACCEL_SENSITIVITY_G_PER_LSB;

    return IMU_OK;
}
