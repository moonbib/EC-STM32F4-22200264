/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 10-12-2026
Language/ver     : C in VS Code
Description      : Jedi Simulator - IMU Sensor Library
/----------------------------------------------------------------*/

#include "jediMPU6050.h"
#include <stdio.h>

#define IMU_TIMEOUT 2000000UL
#define IMU_ERRORS (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_OVR)

static GyroData_t gyroOffset = {0};
static uint8_t deviceID = 0;
static const char *errorStage = "NONE";
static uint32_t errorSR1, errorSR2, errorCR1;
static uint32_t pinsBeforeEnable, sr2AfterEnable;

// Capture failure state before any recovery; no UART in a transaction.
static bool fail(const char *stage)
{
    errorStage = stage;
    errorSR1 = I2C1->SR1;
    errorSR2 = I2C1->SR2;
    errorCR1 = I2C1->CR1;
    return false;
}

static bool wait_flag(uint32_t flag)
{
    for (uint32_t i = 0; i < IMU_TIMEOUT; i++)
    {
        uint32_t sr = I2C1->SR1;
        if (sr & IMU_ERRORS) return false;
        if (sr & flag) return true;
    }
    return false;
}

static void clear_addr(void)
{
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

// PB8=SCL, PB9=SDA; APB1=42 MHz, I2C=100 kHz.
static void IMU_I2C_setup(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    GPIOB->OTYPER |= (3U << 8);
    GPIOB->OSPEEDR |= (0xFU << 16);
    GPIOB->PUPDR &= ~(0xFU << 16);
    GPIOB->AFR[1] &= ~0xFFU;
    GPIOB->AFR[1] |=  0x44U;
    GPIOB->MODER &= ~(0xFU << 16);
    GPIOB->MODER |=  (0xAU << 16);

    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    I2C1->CR1 = 0;
    I2C1->CR2 = 42;
    I2C1->CCR = 210;
    I2C1->TRISE = 43;
    pinsBeforeEnable = GPIOB->IDR;
    I2C1->CR1 |= I2C_CR1_PE;
    sr2AfterEnable = I2C1->SR2;
}

static bool bus_ready(void)
{
    for (uint32_t i = 0; i < IMU_TIMEOUT; i++)
        if (!(I2C1->SR2 & I2C_SR2_BUSY)) return true;
    return fail("BUSY");
}

static bool start_address(uint8_t address)
{
    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_flag(I2C_SR1_SB))
        return fail((address & 1U) ? "RESTART/SB" : "START/SB");
    I2C1->DR = address;
    if (!wait_flag(I2C_SR1_ADDR))
        return fail((address & 1U) ? "ADDR READ" : "ADDR WRITE");
    return true;
}

bool MPU6050_writeReg(uint8_t reg, uint8_t data)
{
    if (!bus_ready()) return false;
    if (!start_address(MPU6050_ADDR << 1)) return false;
    clear_addr();
    if (!wait_flag(I2C_SR1_TXE)) return fail("WRITE REG/TXE");
    I2C1->DR = reg;
    if (!wait_flag(I2C_SR1_TXE)) return fail("WRITE DATA/TXE");
    I2C1->DR = data;
    if (!wait_flag(I2C_SR1_BTF)) return fail("WRITE DATA/BTF");
    I2C1->CR1 |= I2C_CR1_STOP;
    return true;
}

// Same one-byte and 3+ byte reception as the successful test.
// Two-byte reception is deliberately not supported in this debug version.
bool MPU6050_readReg(uint8_t reg, uint8_t *data, uint32_t len)
{
    if (!data || len == 0 || len == 2)
        return fail("INVALID READ ARGUMENT");
    if (!bus_ready()) return false;

    I2C1->CR1 &= ~I2C_CR1_POS;
    I2C1->CR1 |= I2C_CR1_ACK;

    if (!start_address(MPU6050_ADDR << 1)) return false;
    clear_addr();
    if (!wait_flag(I2C_SR1_TXE)) return fail("READ REG/TXE");
    I2C1->DR = reg;
    if (!wait_flag(I2C_SR1_BTF)) return fail("READ REG/BTF");

    // Repeated START
    if (!start_address((MPU6050_ADDR << 1) | 1)) return false;

    if (len == 1)
    {
        I2C1->CR1 &= ~I2C_CR1_ACK;
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        clear_addr();
        I2C1->CR1 |= I2C_CR1_STOP;
        __set_PRIMASK(primask);

        if (!wait_flag(I2C_SR1_RXNE)) return fail("RXNE 1 BYTE");
        data[0] = (uint8_t)I2C1->DR;
        return true;
    }

    clear_addr();
    while (len > 3)
    {
        if (!wait_flag(I2C_SR1_RXNE)) return fail("RXNE MULTI");
        *data++ = (uint8_t)I2C1->DR;
        len--;
    }

    // Last three bytes: same sequence as the successful test.
    if (!wait_flag(I2C_SR1_BTF)) return fail("LAST 3/BTF");
    I2C1->CR1 &= ~I2C_CR1_ACK;
    *data++ = (uint8_t)I2C1->DR;
    if (!wait_flag(I2C_SR1_BTF)) return fail("LAST 2/BTF");
    I2C1->CR1 |= I2C_CR1_STOP;
    *data++ = (uint8_t)I2C1->DR;
    *data = (uint8_t)I2C1->DR;
    return true;
}

bool MPU6050_init(void)
{
    deviceID = 0;
    gyroOffset = (GyroData_t){0};
    errorStage = "NONE";
    errorSR1 = errorSR2 = errorCR1 = 0;

    IMU_I2C_setup();
    delay_ms(100);

    if (!MPU6050_readReg(MPU6050_WHO_AM_I, &deviceID, 1))
        return false;
    if (deviceID != 0x68 && deviceID != 0x98)
        return fail("INVALID WHO_AM_I");

    if (!MPU6050_writeReg(MPU6050_PWR_MGMT_1, 0x01)) return false;
    delay_ms(100);
    if (!MPU6050_writeReg(MPU6050_CONFIG, 0x03)) return false;
    if (!MPU6050_writeReg(MPU6050_SMPLRT_DIV, 0x09)) return false;
    if (!MPU6050_writeReg(MPU6050_GYRO_CONFIG, 0x18)) return false;
    if (!MPU6050_writeReg(MPU6050_ACCEL_CONFIG, 0x08)) return false;
    if (deviceID == 0x98 &&
        !MPU6050_writeReg(MPU6050_ACCEL_CONFIG2, 0x03)) return false;
    delay_ms(100);
    return true;
}

uint8_t MPU6050_getDeviceID(void)
{
    return deviceID;
}

static int16_t convert_raw(const uint8_t *p)
{
    return (int16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static bool MPU6050_readRaw(GyroData_t *gyro)
{
    uint8_t data[14];
    if (!MPU6050_readReg(MPU6050_ACCEL_XOUT_H, data, 14)) return false;
    gyro->x = convert_raw(&data[8]) / GYRO_SENSITIVITY;
    gyro->y = convert_raw(&data[10]) / GYRO_SENSITIVITY;
    gyro->z = convert_raw(&data[12]) / GYRO_SENSITIVITY;
    return true;
}

bool MPU6050_readGyro(GyroData_t *gyro)
{
    if (!gyro || !MPU6050_readRaw(gyro)) return false;
    gyro->x -= gyroOffset.x;
    gyro->y -= gyroOffset.y;
    gyro->z -= gyroOffset.z;
    return true;
}

bool MPU6050_calibrate(void)
{
    GyroData_t gyro, sum = {0};
    for (uint32_t i = 0; i < GYRO_CAL_SAMPLES; i++)
    {
        if (!MPU6050_readRaw(&gyro)) return false;
        sum.x += gyro.x;
        sum.y += gyro.y;
        sum.z += gyro.z;
        delay_ms(GYRO_CAL_DELAY);
    }
    gyroOffset.x = sum.x / GYRO_CAL_SAMPLES;
    gyroOffset.y = sum.y / GYRO_CAL_SAMPLES;
    gyroOffset.z = sum.z / GYRO_CAL_SAMPLES;
    return true;
}

float MPU6050_getMagnitude(GyroData_t gyro)
{
    return sqrtf(gyro.x * gyro.x + gyro.y * gyro.y + gyro.z * gyro.z);
}

// Call only after a failure; values are captured before cleanup.
void MPU6050_printDebug(void)
{
    printf("I2C FAIL: %s\r\n", errorStage);
    printf("I2C enable: before SCL:%u SDA:%u | after BUSY:%u\r\n",
           (unsigned)((pinsBeforeEnable >> 8) & 1U),
           (unsigned)((pinsBeforeEnable >> 9) & 1U),
           (unsigned)((sr2AfterEnable & I2C_SR2_BUSY) != 0));
    printf("SR1: 0x%04lX | SR2: 0x%04lX | CR1: 0x%04lX\r\n",
           (unsigned long)errorSR1, (unsigned long)errorSR2,
           (unsigned long)errorCR1);
    printf("AF:%u BERR:%u ARLO:%u OVR:%u BUSY:%u\r\n",
           !!(errorSR1 & I2C_SR1_AF), !!(errorSR1 & I2C_SR1_BERR),
           !!(errorSR1 & I2C_SR1_ARLO), !!(errorSR1 & I2C_SR1_OVR),
           !!(errorSR2 & I2C_SR2_BUSY));
    printf("SCL:%u SDA:%u | CR2:%lu CCR:%lu\r\n",
           !!(GPIOB->IDR & (1U << 8)), !!(GPIOB->IDR & (1U << 9)),
           (unsigned long)I2C1->CR2, (unsigned long)I2C1->CCR);
    printf("RCC CFGR: 0x%08lX\r\n", (unsigned long)RCC->CFGR);
}
