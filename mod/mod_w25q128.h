#ifndef __MOD_W25Q128_H
#define __MOD_W25Q128_H

#include "bsp_w25q128.h"


#define W25Q_CS_Pin GPIO_PIN_1
#define W25Q_CS_GPIO_Port GPIOC

#define bsp_w25q128_CS_LOW() HAL_GPIO_WritePin(W25Q_CS_GPIO_Port, W25Q_CS_Pin, GPIO_PIN_RESET)
#define bsp_w25q128_CS_HIGH() HAL_GPIO_WritePin(W25Q_CS_GPIO_Port, W25Q_CS_Pin, GPIO_PIN_SET)


/* ===== 容量与粒度 ===== */
#define W25Q_PAGE_SIZE          256u
#define W25Q_SECTOR_SIZE        4096u
#define W25Q_BLOCK64_SIZE       65536u

/* ===== 指令码（W25Q128 用 3 字节地址版） ===== */
#define W25Q_CMD_WRITE_EN       0x06
#define W25Q_CMD_READ_SR1       0x05
#define W25Q_CMD_READ_ID        0x9F
#define W25Q_CMD_READ           0x03    /* 3 字节地址读数据 */
#define W25Q_CMD_PP             0x02    /* 3 字节地址页编程 */
#define W25Q_CMD_SE             0x20    /* 3 字节地址 4KB 扇区擦 */
#define W25Q_CMD_BE_64K         0xD8    /* 3 字节地址 64KB 块擦 */

#define W25Q_CMD_CHIP_ERASE     0xC7


void mod_w25q128_text_Task(void *params);


#endif
