#ifndef __OLED_H
#define __OLED_H



typedef struct {
    uint8_t width;          // 字符宽度（像素），任意值
    uint8_t height;         // 字符高度（像素），必须是 8 的倍数：8/16/24...
    const uint8_t *data;    // 字库数据
} OLED_Font;

typedef struct typFNT_GB16 {
    unsigned char Index[2];   // ② char → unsigned char，避免 0xFF 变 -1
    unsigned char Msk[32];
} typFNT_GB16;                // 顺便加个 typedef 名，用起来方便


#define OLED_ADDR     0x3C        // 7位地址，SA0=1 时改 0x3D
#define OLED_ADDR8    (OLED_ADDR << 1)   // HAL 需要的 8 位地址
#define OLED_CMD      0x00        // 控制字节：命令
#define OLED_DAT      0x40        // 控制字节：数据
#define OLED_WIDTH  128
#define OLED_HEIGHT 64
#define OLED_PAGES  (OLED_HEIGHT / 8)   // 8




void OLED_Task(void *params);
void OLED_Refresh(void);
void OLED_Init(void);
void OLED_ShowChar(uint8_t x, uint8_t page, uint8_t ch, const OLED_Font *font);
void OLED_ShowString(uint8_t x, uint8_t page, const char *s, const OLED_Font *font);
void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, const OLED_Font *font);
void OLED_ShowChinese(uint8_t x, uint8_t page, const char *cn,
                      const typFNT_GB16 *hz, uint16_t count);
void OLED_ShowChineseStr(uint8_t x, uint8_t page, const char *s,
                         const typFNT_GB16 *hz, uint16_t count);
#endif
