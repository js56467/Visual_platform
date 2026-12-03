#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "i2c.h"
#include "mod_oled.h"
#include "mod_oled_font.h"


const OLED_Font Font_8x16;

uint8_t OLED_FrameBuf[OLED_PAGES][OLED_WIDTH];  // 显存镜像

/* 存的ascll码 */
const OLED_Font font_8x16 = {8, 16, OLED_ASCLL_8x16Mo};

/* 存的中文  如果要显示其他中文则要另外设定一个数组 写入例如WenDu的汉字内码  然后调用showChinese函数显示出来 */
static const char ni_hao[] = {0xC4, 0xE3, 0xBA, 0xC3};

void OLED_WriteCmd(uint8_t cmd) {
    uint8_t buf[2] = {OLED_CMD, cmd};
    HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR8, buf, 2, 100);
}

void OLED_WriteData(uint8_t dat) {
    uint8_t buf[2] = {OLED_DAT, dat};
    HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR8, buf, 2, 100);
}

// 连续写一页(≤128字节)数据：0x40 + N 个数据，一次事务
void OLED_WriteDataBuf(uint8_t *dat, uint16_t len) {
    static uint8_t buf[129];
    buf[0] = OLED_DAT;
    memcpy(&buf[1], dat, len);
    HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDR8, buf, len + 1, 200);
}


void OLED_Clear(void) {
    memset(OLED_FrameBuf, 0x00, sizeof(OLED_FrameBuf));  // 清显存
    OLED_Refresh();                                      // 刷上屏
}

void OLED_Fill(void) {              // 全屏点亮
    uint8_t one[128];
    memset(one, 0xFF, sizeof(one));
    for (uint8_t page = 0; page < 8; page++) {
        OLED_WriteCmd(0xB0 + page);
        OLED_WriteCmd(0x00);
        OLED_WriteCmd(0x10);
        OLED_WriteDataBuf(one, 128);
    }
}

// 其它常用：OLED_WriteCmd(0xAF) 开 / (0xAE) 关 / (0xA7) 反显 / (0xA6) 正常
// 对比度：OLED_WriteCmd(0x81); OLED_WriteCmd(亮度 0~255);

void OLED_Init(void) {
    HAL_Delay(100);            // 上电等 RES# 释放（高）

    OLED_WriteCmd(0xAE);        // ① 关显示（先关，配完再开）

    OLED_WriteCmd(0xD5);        // 时钟分频 / 振荡频率
    OLED_WriteCmd(0x80);        //    推荐 0x80

    OLED_WriteCmd(0xA8);        // 多路复用比 MUX
    OLED_WriteCmd(0x3F);        //    1/64 duty（128x64 固定 0x3F）

    OLED_WriteCmd(0xD3);        // 显示偏移
    OLED_WriteCmd(0x00);        //    0

    OLED_WriteCmd(0x40);        // 显示起始行 = 第 0 行

    OLED_WriteCmd(0x8D);        // ★ 电荷泵设置（本版本手册必须！）
    OLED_WriteCmd(0x14);        //    ★ 使能内部电荷泵

    OLED_WriteCmd(0x20);        // 内存寻址模式
    OLED_WriteCmd(0x02);        //    页寻址模式（00=水平, 01=垂直, 10=页）

    OLED_WriteCmd(0xA1);        // 段重映射（列127→SEG0，左右镜像）
    OLED_WriteCmd(0xC8);        // COM 扫描方向（从下往上）

    OLED_WriteCmd(0xDA);        // COM 引脚硬件配置
    OLED_WriteCmd(0x12);        //    128x64 常用 0x12（手册流程图写 0x02，也可）

    OLED_WriteCmd(0x81);        // 对比度
    OLED_WriteCmd(0x7F);        //    0x7F 默认，0xCF 更亮

    OLED_WriteCmd(0xD9);        // 预充电周期
    OLED_WriteCmd(0x22);        //    默认 0x22（0xF1 也常用）

    OLED_WriteCmd(0xDB);        // VCOMH 反偏压
    OLED_WriteCmd(0x30);        //    ~0.83*VCC（0x20 默认 / 0x40 也常用）

    OLED_WriteCmd(0xA4);        // 整体显示 OFF（输出跟随 RAM，正常要这个）
    OLED_WriteCmd(0xA6);        // 正常显示（0xA7 反显）

    OLED_Clear();               // 清屏

    OLED_WriteCmd(0xAF);        // ② 开显示
}

// 把整块显存刷到 OLED（页寻址，逐页写 128 字节）
void OLED_Refresh(void) {
    for (uint8_t page = 0; page < OLED_PAGES; page++) {
        OLED_WriteCmd(0xB0 + page);
        OLED_WriteCmd(0x00);
        OLED_WriteCmd(0x10);
        OLED_WriteDataBuf(OLED_FrameBuf[page], OLED_WIDTH);
    }
}



// 在 (x, page) 显示一个字符。x=列(0~127)，page=页(0~7)
void OLED_ShowChar(uint8_t x, uint8_t page, uint8_t ch, const OLED_Font *font) {
    uint8_t pages = font->height / 8;                 // 占几页
    const uint8_t *glyph =
        font->data + (ch - ' ') * (font->width * pages);  // 定位到该字符
    for (uint8_t pg = 0; pg < pages; pg++)
        for (uint8_t col = 0; col < font->width; col++)
            OLED_FrameBuf[page + pg][x + col] = glyph[pg * font->width + col];
}



void OLED_ShowString(uint8_t x, uint8_t page, const char *s, const OLED_Font *font) {
    while (*s) { OLED_ShowChar(x, page, (uint8_t)*s++, font); x += font->width; }
	OLED_Refresh();
}



void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, const OLED_Font *font) {
    char buf[12];
    sprintf(buf, "%d", num);
    OLED_ShowString(x, page, buf, font);
	//   OLED_Refresh在全部显示完成以后再刷速度更快
	//OLED_Refresh();
}


// 显示一个 16×16 汉字（page 填偶数 0/2/4/6）
// cn: 指向汉字 GBK 内码的 2 个字节
// hz: 字库数组首地址；count: 字库里的汉字个数
void OLED_ShowChinese(uint8_t x, uint8_t page, const char *cn,
                      const typFNT_GB16 *hz, uint16_t count)
{
    for (uint16_t i = 0; i < count; i++) {
        // 逐个比对 2 字节 GBK 内码
        if (hz[i].Index[0] == (uint8_t)cn[0] &&
            hz[i].Index[1] == (uint8_t)cn[1])
        {
            // 找到：写 16×16 = 2 页 × 16 列
            for (uint8_t pg = 0; pg < 2; pg++)
                for (uint8_t col = 0; col < 16; col++)
                    OLED_FrameBuf[page + pg][x + col] = hz[i].Msk[pg * 16 + col];
            return;
        }
    }
	OLED_Refresh();
}

// 显示一串汉字（GBK 编码，每个汉字 2 字节，列号每次 +16）
void OLED_ShowChineseStr(uint8_t x, uint8_t page, const char *s,
                         const typFNT_GB16 *hz, uint16_t count)
{
    while (*s) {
        OLED_ShowChinese(x, page, s, hz, count);
        s += 2;    // GBK 一个汉字 2 字节
        x += 16;   // 16×16 一个汉字宽 16 像素
    }
	OLED_Refresh();
}











void OLED_Task(void *params) {
    OLED_Init();
    OLED_ShowString(0, 0, "Hello F4!", &font_8x16);   // 写显存
    OLED_ShowNum(0, 2, 12345, &font_8x16);            // 写显存
    OLED_Refresh();                                    // ★ 加这句，把字刷上屏
	
    while (1) {
        vTaskDelay(1000);
        // 以后要改显示内容：先改显存，再 OLED_Refresh()
		OLED_Clear();
		OLED_ShowString(0, 6, "Hello F4!", &font_8x16);
		OLED_ShowChineseStr(0, 0, ni_hao, GB_16, sizeof(GB_16) / sizeof(GB_16[0]));
    }
}
