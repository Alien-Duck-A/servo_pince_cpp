/*
 * led.hpp
 *
 *  Created on: Sep 29, 2026
 *      Author: davi
 */
#include <stdio.h>
#include <string.h>
#include "tim.h"
#include "usart.h"
#include "gpio.h"

#ifndef INC_LED_HPP_
#define INC_LED_HPP_
class led {
private:
	bool isOn = false;
	UART_HandleTypeDef *uHandle = nullptr;
	TIM_HandleTypeDef *tHandle = nullptr;
	uint32_t Channel;
	uint8_t brightness = 0;
	uint8_t step = 10;

	void sendUartMessage(char* text, uint8_t len);
	void applyPWM(uint8_t percentage);

public:
	void set_step(uint8_t step);
	led(UART_HandleTypeDef* uartHandle, TIM_HandleTypeDef *timHandle, uint32_t Channel);
	void turn_on();
	void turn_off();
	void brighten_light();
	void dim_light();
	void set_brightness(uint8_t percentage);
	uint8_t get_brightness();
};




#endif /* INC_LED_HPP_ */
