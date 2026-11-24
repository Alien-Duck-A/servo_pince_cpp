/*
 * led.cpp
 *
 *  Created on: Sep 29, 2026
 *      Author: davi
 */
#include <led.hpp>

led::led(UART_HandleTypeDef* uartHandle, TIM_HandleTypeDef *timHandle, uint32_t Channel){
	this->Channel = Channel;
	this->tHandle = timHandle;
	this->uHandle = uartHandle;
	__HAL_TIM_MOE_ENABLE(timHandle);
	HAL_TIM_PWM_Start(timHandle,Channel);

}

void led::applyPWM(uint8_t percentage){
	if (tHandle == nullptr) return;
	if (percentage > 100) percentage = 100;
	this->brightness = percentage;
	this->isOn = (percentage > 0) ? true : false;
	uint32_t val = __HAL_TIM_GET_AUTORELOAD(tHandle);
	__HAL_TIM_SET_COMPARE(tHandle, Channel, (val*percentage)/100);
}

void led::set_step(uint8_t step){
	if (step <= 100) this->step = step;
}

void led::sendUartMessage(char* text, uint8_t len){
	/*
	if (uHandle == nullptr) return;
	HAL_Delay(5);
	HAL_UART_Transmit(uHandle, (uint8_t*)text, len,100);
	HAL_Delay(5);
	*/
}

void led::turn_on(){
	applyPWM(100);
	const uint8_t len = 9;
	char text[len] = "LED ON\r\n";
	sendUartMessage(text, len);
}
void led::turn_off(){
	applyPWM(0);
	const uint8_t len = 10;
	char text[len] = "LED OFF\r\n";
	sendUartMessage(text, len);
}
void led::brighten_light(){
	if (brightness == 100){
		char text[] = "LED is already fully on\r\n";
		sendUartMessage(text, sizeof(text));
	}
	applyPWM(this->brightness + this->step);
	char text[35];
	sprintf(text, "Increased brightness: %d%%\r\n", this->brightness);
	int len = strlen(text);
	sendUartMessage(text, len);
}
void led::dim_light(){
	if (brightness >= step){ applyPWM(this->brightness - this->step); }
	else if(this->brightness == 0){
		char text[] = "LED is already fully off\r\n";
		sendUartMessage(text, sizeof(text));
		return;
	}
	else { applyPWM(0); }
	char text[32];
	sprintf(text, "Brightness dimmed: %d%%\r\n", this->brightness);
	int len = strlen(text);
	sendUartMessage(text, len);
}
void led::set_brightness(uint8_t percentage){
	applyPWM(percentage);
	char text[25];
	sprintf(text, "Brightness: %d%%\r\n", this->brightness);
	int len = strlen(text);
	sendUartMessage(text, len);
}
uint8_t led::get_brightness(){
	char text[25];
	sprintf(text, "Brightness: %d%%\r\n", this->brightness);
	int len = strlen(text);
	sendUartMessage(text, len);
	return this->brightness;
}




