#include "halLed.h"
#include <led_strip.h>

static led_strip_handle_t ledHandle;

void ledInit(void){
	led_strip_config_t strip_config = {
	    .strip_gpio_num = LED_PIN,
	    .max_leds = 1, // at least one LED on board
	};
	led_strip_rmt_config_t rmt_config = {
	    .resolution_hz = 10 * 1000 * 1000, // 10MHz
	    .flags.with_dma = false,
	};
	led_strip_new_rmt_device(&strip_config, &rmt_config, &ledHandle);
	led_strip_clear(ledHandle);	
}

void ledOn(uint8_t red, uint8_t grn, uint8_t blue){
	led_strip_set_pixel(ledHandle, 0, red, grn, blue);
	led_strip_refresh(ledHandle);
}

void ledOff(void){
	led_strip_set_pixel(ledHandle, 0, 0, 0, 0);
	led_strip_refresh(ledHandle);
}