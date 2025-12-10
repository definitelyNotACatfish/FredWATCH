#ifndef MAIN_ST7789_H_
#define MAIN_ST7789_H_

#include "driver/spi_master.h"

#define TAG "ST7789"
#define	_DEBUG_ 0

#define HOST_ID SPI3_HOST
#define SPI_DEFAULT_FREQUENCY SPI_MASTER_FREQ_80M; // 80MHz

#define rgb565(r, g, b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))

#define RED    rgb565(255,   0,   0) // 0xf800
#define GREEN  rgb565(  0, 255,   0) // 0x07e0
#define BLUE   rgb565(  0,   0, 255) // 0x001f
#define BLACK  rgb565(  0,   0,   0) // 0x0000
#define WHITE  rgb565(255, 255, 255) // 0xffff
#define GRAY   rgb565(128, 128, 128) // 0x8410
#define YELLOW rgb565(255, 255,   0) // 0xFFE0
#define CYAN   rgb565(  0, 156, 209) // 0x04FA
#define PURPLE rgb565(128,   0, 128) // 0x8010

#define ST7789_SLPIN        0x10
#define ST7789_SLPOUT       0x11
#define ST7789_DISPOFF      0x28
#define ST7789_DISPON       0x29
#define ST7789_COLUMN_ADDRESS 0x2a
#define ST7789_PAGE_ADDRESS 0x2b
#define ST7789_MEMORY_WRITE 0x2c
#define ST7789_COMMAND_MODE 0
#define ST7789_DATA_MODE  	1

typedef struct {
	uint16_t _width;
	uint16_t _height;
	uint16_t _offsetx;
	uint16_t _offsety;
	gpio_num_t _dc;
	gpio_num_t _bl;
	spi_device_handle_t _SPIHandle;
} TFT_t;

void spi_clock_speed(int speed);
void spi_master_init(TFT_t * dev, gpio_num_t GPIO_MOSI, gpio_num_t GPIO_SCLK, gpio_num_t GPIO_CS, gpio_num_t GPIO_DC, gpio_num_t GPIO_RESET, gpio_num_t GPIO_BL);
bool spi_master_write_bytes(spi_device_handle_t SPIHandle, const uint8_t* Data, size_t DataLength);
bool spi_master_write_command(TFT_t * dev, uint8_t cmd);
bool spi_master_write_data_byte(TFT_t * dev, uint8_t data);
bool spi_master_write_addr(TFT_t * dev, uint16_t addr1, uint16_t addr2);
bool spi_master_write_color(TFT_t * dev, uint16_t color, uint16_t size);

void lcdInit(TFT_t * dev, int width, int height, int offsetx, int offsety);
void delayMS(int ms);

void lcdDrawRectBlob(TFT_t * dev, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t *color);
void lcdFillScreen(TFT_t * dev, uint16_t color);

void lcdDisplayOff(TFT_t * dev);
void lcdDisplayOn(TFT_t * dev);
void lcdBacklightOff(TFT_t * dev);
void lcdBacklightOn(TFT_t * dev);
void lcdInversionOff(TFT_t * dev);
void lcdInversionOn(TFT_t * dev);


#endif /* MAIN_ST7789_H_ */

