/*
  diskio_sdio.c - FatFs disk I/O for a microSD card on the STM32F103 SDIO peripheral

  Used by the Creality V4.2.x laser variant (boards/creality_v4.2.x_map.h, SDCARD_SDIO):
  D0 = PC8, D1-D3 = PC9-PC11, CK = PC12, CMD = PD2.

  Polling mode, 1-bit bus, about 2 MHz bus clock: slow enough that the 32-word SDIO FIFO
  cannot under- or overrun while grblHAL interrupts are being served, and still far faster
  than the 115200 baud link the files arrive on.

  Part of grblHAL - see COPYING (GPLv3).
*/

#include "driver.h"

#if SDCARD_ENABLE && SDCARD_SDIO

#include <stdint.h>
#include <stdbool.h>

#include "ff.h"
#include "diskio.h"

#define SD_TIMEOUT_MS   1000    // per HAL block transfer
#define SD_RETRIES      3

static SD_HandleTypeDef hsd = {
    .Instance = SDIO,
    .Init.ClockEdge = SDIO_CLOCK_EDGE_RISING,
    .Init.ClockBypass = SDIO_CLOCK_BYPASS_DISABLE,
    .Init.ClockPowerSave = SDIO_CLOCK_POWER_SAVE_DISABLE,
    .Init.BusWide = SDIO_BUS_WIDE_1B,
    .Init.HardwareFlowControl = SDIO_HARDWARE_FLOW_CONTROL_DISABLE,
    .Init.ClockDiv = 34 // SDIO_CK = HCLK / (ClockDiv + 2) = 72 MHz / 36 = 2 MHz
};

static volatile DSTATUS Stat = STA_NOINIT;

static void sdio_gpio_init (void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_SDIO_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {
        .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_HIGH
    };

    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_12;    // D0, CK
    HAL_GPIO_Init(GPIOC, &gpio);

    gpio.Pin = GPIO_PIN_2;                  // CMD
    HAL_GPIO_Init(GPIOD, &gpio);

    gpio.Mode = GPIO_MODE_INPUT;            // D1-D3 unused in 1-bit mode
    gpio.Pull = GPIO_PULLUP;
    gpio.Pin = GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11;
    HAL_GPIO_Init(GPIOC, &gpio);
}

// Wait until the card has finished programming and is ready for the next command.
static bool wait_ready (uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();

    do {
        if(HAL_SD_GetCardState(&hsd) == HAL_SD_CARD_TRANSFER)
            return true;
    } while(HAL_GetTick() - start < timeout_ms);

    return false;
}

DSTATUS disk_initialize (BYTE pdrv)
{
    if(pdrv)
        return STA_NOINIT;

    static bool gpio_ok = false;

    if(!gpio_ok) {
        sdio_gpio_init();
        gpio_ok = true;
    }

    if(hsd.State != HAL_SD_STATE_RESET)
        HAL_SD_DeInit(&hsd);

    Stat = HAL_SD_Init(&hsd) == HAL_OK ? 0 : STA_NOINIT;

    return Stat;
}

DSTATUS disk_status (BYTE pdrv)
{
    return pdrv ? STA_NOINIT : Stat;
}

DRESULT disk_read (BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    if(pdrv || !count)
        return RES_PARERR;

    if(Stat & STA_NOINIT)
        return RES_NOTRDY;

    uint_fast8_t retries = SD_RETRIES;

    do {
        if(wait_ready(SD_TIMEOUT_MS) &&
            HAL_SD_ReadBlocks(&hsd, buff, (uint32_t)sector, count, SD_TIMEOUT_MS * count) == HAL_OK)
            return RES_OK;
        hsd.ErrorCode = HAL_SD_ERROR_NONE;
        hsd.State = HAL_SD_STATE_READY;
    } while(--retries);

    return RES_ERROR;
}

#if FF_FS_READONLY == 0

DRESULT disk_write (BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    if(pdrv || !count)
        return RES_PARERR;

    if(Stat & STA_NOINIT)
        return RES_NOTRDY;

    uint_fast8_t retries = SD_RETRIES;

    do {
        if(wait_ready(SD_TIMEOUT_MS) &&
            HAL_SD_WriteBlocks(&hsd, (uint8_t *)buff, (uint32_t)sector, count, SD_TIMEOUT_MS * count) == HAL_OK &&
             wait_ready(SD_TIMEOUT_MS))
            return RES_OK;
        hsd.ErrorCode = HAL_SD_ERROR_NONE;
        hsd.State = HAL_SD_STATE_READY;
    } while(--retries);

    return RES_ERROR;
}

#endif

DRESULT disk_ioctl (BYTE pdrv, BYTE cmd, void *buff)
{
    if(pdrv)
        return RES_PARERR;

    if(Stat & STA_NOINIT)
        return RES_NOTRDY;

    HAL_SD_CardInfoTypeDef info;
    DRESULT res = RES_OK;

    switch(cmd) {

        case CTRL_SYNC:
            res = wait_ready(SD_TIMEOUT_MS) ? RES_OK : RES_ERROR;
            break;

        case GET_SECTOR_COUNT:
            HAL_SD_GetCardInfo(&hsd, &info);
            *(LBA_t *)buff = info.LogBlockNbr;
            break;

        case GET_SECTOR_SIZE:
            *(WORD *)buff = 512;
            break;

        case GET_BLOCK_SIZE:
            HAL_SD_GetCardInfo(&hsd, &info);
            *(DWORD *)buff = info.LogBlockSize / 512;
            break;

        default:
            res = RES_PARERR;
            break;
    }

    return res;
}

// Called every 10 ms from HAL_IncTick() (Src/driver.c); the SPI driver uses it for timeouts.
void disk_timerproc (void)
{
}

// No RTC: fixed file time stamp 2026-01-01 00:00.
DWORD get_fattime (void)
{
    return ((DWORD)(2026 - 1980) << 25) | (1UL << 21) | (1UL << 16);
}

#endif // SDCARD_ENABLE && SDCARD_SDIO
