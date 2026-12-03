#ifndef __bsp_w25q128_H
#define __bsp_w25q128_H




void bsp_w25q128_writereg( uint8_t *cmd,uint16_t len);
void bsp_w25q128_readreg(uint8_t *receive_data, uint16_t len);

#endif
