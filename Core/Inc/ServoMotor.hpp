/*
 * ServoMotor.h
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */
#include "usart.h"
#include <stdio.h>

#ifndef INC_SERVOMOTOR_HPP_
#define INC_SERVOMOTOR_HPP_

class ServoMotor {
public:
	ServoMotor() = delete;
	ServoMotor(UART_HandleTypeDef* uartHandle);
	ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId);
	~ServoMotor();
	void rotate(size_t speed, size_t degree);
	void stop();
private:
	UART_HandleTypeDef *uHandle = nullptr;
	const uint8_t motorId;
	//Driver attribute tb determined

	uint8_t getPosition();
	uint8_t getSpeed();
	uint8_t getCurrent();
};

#endif /* INC_SERVOMOTOR_HPP_ */
