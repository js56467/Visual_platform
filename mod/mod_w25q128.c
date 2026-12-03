#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "bsp_w25q128.h"
#include "mod_w25q128.h"
#include "mod_oled.h"


extern const OLED_Font font_8x16;


// 写使能
void mod_w25q128_write_enable(void)
{
	uint8_t cmd=W25Q_CMD_WRITE_EN;
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1); // 写使能命令
    bsp_w25q128_CS_HIGH();
}

// 读取状态寄存器值
uint8_t mod_w25q128_read_status(void)
{
	uint8_t cmd=W25Q_CMD_READ_SR1;
    uint8_t sta;
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1); // 读状态寄存器 1
    bsp_w25q128_readreg(&sta, 1);                  // 读取状态寄存器值
    bsp_w25q128_CS_HIGH();
    return sta;
}

// 等待忙
void mod_w25q128_wait_busy(void)
{
    while (mod_w25q128_read_status() & 0x01);
     // 检查忙标志位   bit0 = BUSY  0= 空闲，1 = 忙
    
}

// 扇区擦除（4KB）
void mod_w25q128_sector_erase(uint32_t erase_addr)
{
	
	uint8_t cmd=W25Q_CMD_SE;
	uint8_t h_d=(erase_addr >> 16) & 0xFF;
	uint8_t m_d=(erase_addr >> 8) & 0xFF;
	uint8_t l_d=erase_addr & 0xFF;
    mod_w25q128_write_enable(); // 写使能
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1);               // 扇区擦除命令
    bsp_w25q128_writereg(&h_d, 1); // 地址高字节
    bsp_w25q128_writereg(&m_d, 1);  // 地址中字节
    bsp_w25q128_writereg(&l_d, 1);         // 地址低字节
    bsp_w25q128_CS_HIGH();
    mod_w25q128_wait_busy(); // 等待擦除完成
}

// 块擦除(64kb)
void mod_w25q128_block_erase_64k(uint32_t erase_addr)
{
	uint8_t cmd=W25Q_CMD_BE_64K;
	uint8_t h_d=(erase_addr >> 16) & 0xFF;
	uint8_t m_d=(erase_addr >> 8) & 0xFF;
	uint8_t l_d=erase_addr & 0xFF;
	
    mod_w25q128_write_enable(); // 写使能
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1);           // 块擦除命令
    bsp_w25q128_writereg(&h_d, 1); // 地址高字节
    bsp_w25q128_writereg(&m_d, 1);  // 地址中字节
    bsp_w25q128_writereg(&l_d, 1);         // 地址低字节
    bsp_w25q128_CS_HIGH();
    mod_w25q128_wait_busy(); // 等待擦除完成
}

// 整片擦除
void mod_w25q128_chip_erase(void)
{
	uint8_t cmd=W25Q_CMD_CHIP_ERASE;
    mod_w25q128_write_enable(); // 写使能
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1); // 整片擦除命令
    bsp_w25q128_CS_HIGH();
    mod_w25q128_wait_busy(); // 等待擦除完成
}

// 页编程（写一页数据，256字节）
void mod_w25q128_page_program(uint32_t write_addr, uint8_t *data, uint16_t len)
{
	uint8_t cmd=W25Q_CMD_PP;
	uint8_t h_d=(write_addr >> 16) & 0xFF;
	uint8_t m_d=(write_addr >> 8) & 0xFF;
	uint8_t l_d=write_addr & 0xFF;
	
    mod_w25q128_write_enable(); // 写使能
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1);               // 页编程命令
    bsp_w25q128_writereg(&h_d, 1); // 地址高字节
    bsp_w25q128_writereg(&m_d, 1);  // 地址中字节
    bsp_w25q128_writereg(&l_d, 1);         // 地址低字节
    bsp_w25q128_writereg(data, len);                      // 写入数据
    bsp_w25q128_CS_HIGH();
    mod_w25q128_wait_busy(); // 等待写入完成
}

// 页编程任意长度
void mod_w25q128_write(uint32_t write_addr, uint8_t *data, uint16_t len)
{
    uint16_t page_offset = write_addr % W25Q_PAGE_SIZE;  // 页内偏移
    uint16_t page_remain = W25Q_PAGE_SIZE - page_offset; // 页内剩余空间
    if (len <= page_remain)
    { // 数据长度小于等于页内剩余空间
        mod_w25q128_page_program(write_addr, data, len);
    }
    else
    {                                                            // 数据长度大于页内剩余空间
        mod_w25q128_page_program(write_addr, data, page_remain); // 先写满当前页
        write_addr += page_remain;                               // 地址加上已写入的长度
        data += page_remain;                                     // 数据指针加上已写入的长度
        len -= page_remain;                                      // 剩余长度减去已写入的长度
        while (len > W25Q_PAGE_SIZE)
        { // 循环写入整页数据
            mod_w25q128_page_program(write_addr, data, W25Q_PAGE_SIZE);
            write_addr += W25Q_PAGE_SIZE;
            data += W25Q_PAGE_SIZE;
            len -= W25Q_PAGE_SIZE;
        }
        if (len > 0)
        { // 写入剩余不足一页的数据
            mod_w25q128_page_program(write_addr, data, len);
        }
    }
}

//读数据
void mod_w25q128_read(uint32_t read_addr, uint8_t *data, uint16_t len)
{
	uint8_t cmd=W25Q_CMD_READ;
	uint8_t h_d=(read_addr >> 16) & 0xFF;
	uint8_t m_d=(read_addr >> 8) & 0xFF;
	uint8_t l_d=read_addr & 0xFF;
	
    bsp_w25q128_CS_LOW();
    bsp_w25q128_writereg(&cmd, 1);               // 读数据命令
    bsp_w25q128_writereg(&h_d, 1);    // 地址高字节
    bsp_w25q128_writereg(&m_d, 1);     // 地址中字节
    bsp_w25q128_writereg(&l_d, 1);            // 地址低字节
    bsp_w25q128_readreg(data, len);                          // 读取数据
    bsp_w25q128_CS_HIGH();
}

void mod_w25q128_text_Task(void *params){
    bsp_w25q128_CS_HIGH();
	uint8_t tx_data[16] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10};
    uint8_t rx_data[16] = {0};
    mod_w25q128_block_erase_64k(0x000000); // 擦除第一个 64KB 块
    mod_w25q128_write(0x000000, tx_data, 16); // 写入数据
    mod_w25q128_read(0x000000, rx_data, 16); // 读取数据
    for(uint8_t i=0; i<16; i++){
    OLED_ShowNum(8*i, 0, rx_data[i], &font_8x16);
    }
	OLED_Refresh();
    
    while(1){


    }


}
