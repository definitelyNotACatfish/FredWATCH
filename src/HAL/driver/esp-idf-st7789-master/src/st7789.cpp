#include <string.h>
#include <inttypes.h>
#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <driver/spi_master.h>
#include <driver/gpio.h>
#include "esp_log.h"

#include "st7789.h"


int clock_speed_hz = SPI_DEFAULT_FREQUENCY;


void spi_clock_speed(int speed) {
    ESP_LOGI(TAG, "SPI clock speed=%d MHz", speed/1000000);
    clock_speed_hz = speed;
}


void spi_master_init(TFT_t * dev, gpio_num_t GPIO_MOSI, gpio_num_t GPIO_SCLK, gpio_num_t GPIO_CS, gpio_num_t GPIO_DC, gpio_num_t GPIO_RESET, gpio_num_t GPIO_BL)
{
	esp_err_t ret;

	ESP_LOGI(TAG, "GPIO_CS=%d",GPIO_CS);
	if ( GPIO_CS >= 0 ) {
		//gpio_pad_select_gpio( GPIO_CS );
		gpio_reset_pin( GPIO_CS );
		gpio_set_direction( GPIO_CS, GPIO_MODE_OUTPUT );
		gpio_set_level( GPIO_CS, 1 );
	}

	ESP_LOGI(TAG, "GPIO_DC=%d",GPIO_DC);
	//gpio_pad_select_gpio( GPIO_DC );
	gpio_reset_pin( GPIO_DC );
	gpio_set_direction( GPIO_DC, GPIO_MODE_OUTPUT );
	gpio_set_level( GPIO_DC, ST7789_COMMAND_MODE );

	ESP_LOGI(TAG, "GPIO_RESET=%d",GPIO_RESET);
	if ( GPIO_RESET >= 0 ) {
		//gpio_pad_select_gpio( GPIO_RESET );
		gpio_reset_pin( GPIO_RESET );
		gpio_set_direction( GPIO_RESET, GPIO_MODE_OUTPUT );
		gpio_set_level( GPIO_RESET, 1 );
		delayMS(100);
		gpio_set_level( GPIO_RESET, 0 );
		delayMS(100);
		gpio_set_level( GPIO_RESET, 1 );
		delayMS(100);
	}

	ESP_LOGI(TAG, "GPIO_BL=%d",GPIO_BL);
	if ( GPIO_BL >= 0 ) {
		//gpio_pad_select_gpio(GPIO_BL);
		gpio_reset_pin(GPIO_BL);
		gpio_set_direction( GPIO_BL, GPIO_MODE_OUTPUT );
		gpio_set_level( GPIO_BL, 0 );
	}

	ESP_LOGI(TAG, "GPIO_MOSI=%d",GPIO_MOSI);
	ESP_LOGI(TAG, "GPIO_SCLK=%d",GPIO_SCLK);
	spi_bus_config_t buscfg = {
		.mosi_io_num = GPIO_MOSI,
		.miso_io_num = -1,
		.sclk_io_num = GPIO_SCLK,
		.quadwp_io_num = -1,
		.quadhd_io_num = -1,
		.max_transfer_sz = 0,
		.flags = 0
	};

	ret = spi_bus_initialize( HOST_ID, &buscfg, SPI_DMA_CH_AUTO );
	ESP_LOGD(TAG, "spi_bus_initialize=%d",ret);
	assert(ret==ESP_OK);

	spi_device_interface_config_t devcfg;
	memset(&devcfg, 0, sizeof(devcfg));
	devcfg.clock_speed_hz = clock_speed_hz;
	devcfg.queue_size = 1;
	devcfg.mode = 2;
	devcfg.flags = SPI_DEVICE_NO_DUMMY | SPI_DEVICE_HALFDUPLEX;

	if ( GPIO_CS >= 0 ) {
		devcfg.spics_io_num = GPIO_CS;
	} else {
		devcfg.spics_io_num = -1;
	}
	
	spi_device_handle_t handle;
	ret = spi_bus_add_device( HOST_ID, &devcfg, &handle);
	ESP_LOGD(TAG, "spi_bus_add_device=%d",ret);
	assert(ret==ESP_OK);
	dev->_dc = GPIO_DC;
	dev->_bl = GPIO_BL;
	dev->_SPIHandle = handle;
}


bool spi_master_write_bytes(spi_device_handle_t SPIHandle, const uint8_t* Data, size_t DataLength)
{
	spi_transaction_t SPITransaction;

	if(DataLength == 0) { return true; }

	memset( &SPITransaction, 0, sizeof( spi_transaction_t ) );
	SPITransaction.length = DataLength * 8;
	SPITransaction.tx_buffer = Data;
	return spi_device_transmit( SPIHandle, &SPITransaction ) == ESP_OK ? true : false;
}


bool spi_master_write_command(TFT_t * dev, uint8_t cmd)
{
	gpio_set_level( dev->_dc, ST7789_COMMAND_MODE );
	return spi_master_write_bytes( dev->_SPIHandle, &cmd, 1 );
}


bool spi_master_write_data_byte(TFT_t * dev, uint8_t data)
{
	gpio_set_level( dev->_dc, ST7789_DATA_MODE );
	bool result = spi_master_write_bytes( dev->_SPIHandle, &data, 1 );
	gpio_set_level( dev->_dc, ST7789_COMMAND_MODE );
	return result;
}


bool spi_master_write_addr(TFT_t * dev, uint16_t addr1, uint16_t addr2)
{
	static uint8_t Byte[4];
	Byte[0] = (addr1 >> 8) & 0xFF;
	Byte[1] = addr1 & 0xFF;
	Byte[2] = (addr2 >> 8) & 0xFF;
	Byte[3] = addr2 & 0xFF;
	gpio_set_level( dev->_dc, ST7789_DATA_MODE );
	bool result = spi_master_write_bytes( dev->_SPIHandle, Byte, 4);
	gpio_set_level( dev->_dc, ST7789_COMMAND_MODE );
	return result;
}


bool spi_master_write_color(TFT_t * dev, uint16_t color, uint16_t size)
{
	static uint8_t Byte[1024];
	int index = 0;
	for(int i=0;i<size;i++) {
		Byte[index++] = (color >> 8) & 0xFF;
		Byte[index++] = color & 0xFF;
	}
	gpio_set_level( dev->_dc, ST7789_DATA_MODE );
	bool result = spi_master_write_bytes( dev->_SPIHandle, Byte, size*2);
	gpio_set_level( dev->_dc, ST7789_COMMAND_MODE );
	return result;
}


void delayMS(int ms) {
	vTaskDelay( ms / portTICK_PERIOD_MS);
}


void lcdInit(TFT_t * dev, int width, int height, int offsetx, int offsety)
{
	dev->_width = width;
	dev->_height = height;
	dev->_offsetx = offsetx;
	dev->_offsety = offsety;

	spi_master_write_command(dev, 0x01);	//Software Reset
	delayMS(150);

	spi_master_write_command(dev, 0x11);	//Sleep Out
	delayMS(20);
	
	spi_master_write_command(dev, 0x3A);	//Interface Pixel Format
	spi_master_write_data_byte(dev, 0x55);
	delayMS(10);
	
	spi_master_write_command(dev, 0x36);	//Memory Data Access Control
	spi_master_write_data_byte(dev, 0x00);

	spi_master_write_command(dev, 0x2A);	//Column Address Set
	spi_master_write_data_byte(dev, 0x00);
	spi_master_write_data_byte(dev, 0x00);
	spi_master_write_data_byte(dev, 0x00);
	spi_master_write_data_byte(dev, 0xF0);

	spi_master_write_command(dev, 0x2B);	//Row Address Set
	spi_master_write_data_byte(dev, 0x00);
	spi_master_write_data_byte(dev, 0x00);
	spi_master_write_data_byte(dev, 0x00);
	spi_master_write_data_byte(dev, 0xF0);

	lcdInversionOn(dev);
	delayMS(10);

	spi_master_write_command(dev, 0x13);	//Normal Display Mode On
	delayMS(10);

	lcdFillScreen(dev, WHITE);
	lcdDisplayOff(dev);

	if(dev->_bl >= 0) {
		gpio_set_level( dev->_bl, 1 );
	}
}


void lcdDrawRectBlob(TFT_t * dev, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t *color) 
{
	uint16_t _x1 = x1 + dev->_offsetx;
	uint16_t _x2 = x2 + dev->_offsetx;
	uint16_t _y1 = y1 + dev->_offsety;
	uint16_t _y2 = y2 + dev->_offsety;
	uint16_t width = (x2 - x1 + 1);
	uint16_t height = (y2 - y1 + 1);

	spi_master_write_command(dev, ST7789_COLUMN_ADDRESS);
	spi_master_write_addr(dev, _x1, _x2);
	spi_master_write_command(dev, ST7789_PAGE_ADDRESS);
	spi_master_write_addr(dev, _y1, _y2);
	spi_master_write_command(dev, ST7789_MEMORY_WRITE);
	
	const uint32_t bytesPerSpiFrame = 4092; // maximum possible with dma
	uint32_t bytesToSend = width * height * sizeof(uint16_t);
	uint32_t loopsToRun = bytesToSend / bytesPerSpiFrame;
	uint32_t restData = bytesToSend % bytesPerSpiFrame;
	uint32_t arrayIndex=0;

	gpio_set_level( dev->_dc, ST7789_DATA_MODE );
	
	while(loopsToRun--)
	{
		spi_master_write_bytes( dev->_SPIHandle, (uint8_t* )&color[arrayIndex], bytesPerSpiFrame);
		arrayIndex += bytesPerSpiFrame / sizeof(uint16_t);
	}

	if(restData)
		{ spi_master_write_bytes( dev->_SPIHandle, (uint8_t* )&color[arrayIndex], restData); }
	
	gpio_set_level( dev->_dc, ST7789_COMMAND_MODE );
}


void lcdDrawFillRect(TFT_t * dev, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color) {
	if (x1 >= dev->_width) return;
	if (x2 >= dev->_width) x2=dev->_width-1;
	if (y1 >= dev->_height) return;
	if (y2 >= dev->_height) y2=dev->_height-1;

	ESP_LOGD(TAG,"offset(x)=%d offset(y)=%d",dev->_offsetx,dev->_offsety);

	uint16_t _x1 = x1 + dev->_offsetx;
	uint16_t _x2 = x2 + dev->_offsetx;
	uint16_t _y1 = y1 + dev->_offsety;
	uint16_t _y2 = y2 + dev->_offsety;

	spi_master_write_command(dev, 0x2A);	// set column(x) address
	spi_master_write_addr(dev, _x1, _x2);
	spi_master_write_command(dev, 0x2B);	// set Page(y) address
	spi_master_write_addr(dev, _y1, _y2);
	spi_master_write_command(dev, 0x2C);	// Memory Write
	for(int i=_x1;i<=_x2;i++){
		uint16_t size = _y2-_y1+1;
		spi_master_write_color(dev, color, size);
	}
}


void lcdDisplayOff(TFT_t * dev) {
	spi_master_write_command(dev, ST7789_DISPOFF);
	spi_master_write_command(dev, ST7789_SLPIN);
	vTaskDelay(pdMS_TO_TICKS(5)); // Needed regarding datasheet page 182
}
 

void lcdDisplayOn(TFT_t * dev) {
	spi_master_write_command(dev, ST7789_SLPOUT);
  	vTaskDelay(pdMS_TO_TICKS(5)); // Needed regarding datasheet page 184
	spi_master_write_command(dev, ST7789_DISPON);
}


void lcdFillScreen(TFT_t * dev, uint16_t color) {
	lcdDrawFillRect(dev, 0, 0, dev->_width-1, dev->_height-1, color);
}


void lcdBacklightOff(TFT_t * dev) {
	if(dev->_bl >= 0) {
		gpio_set_level( dev->_bl, 0 );
	}
}


void lcdBacklightOn(TFT_t * dev) {
	if(dev->_bl >= 0) {
		gpio_set_level( dev->_bl, 1 );
	}
}


void lcdInversionOff(TFT_t * dev) {
	spi_master_write_command(dev, 0x20); // Display Inversion Off
}


void lcdInversionOn(TFT_t * dev) {
	spi_master_write_command(dev, 0x21); // Display Inversion On
}