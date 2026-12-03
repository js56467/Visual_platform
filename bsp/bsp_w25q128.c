#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "spi.h"
#include "bsp_w25q128.h"


//底层写数据
void bsp_w25q128_writereg( uint8_t *cmd,uint16_t len) {

    HAL_SPI_Transmit(&hspi2, cmd, len, 100);

}

//底层接收数据
void bsp_w25q128_readreg(uint8_t *receive_data, uint16_t len) {
    HAL_SPI_Receive(&hspi2, receive_data, len, 100);
}




