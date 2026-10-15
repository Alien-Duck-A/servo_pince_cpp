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
	ServoMotor(UART_HandleTypeDef* uartHandle);
	virtual ~ServoMotor();
	void rotate(size_t speed, size_t degree);
	void stop();
private:
	UART_HandleTypeDef *uHandle = nullptr;
	const uint8_t motorId;
	//Driver attribute tb determined

	uint8_t getPosition();
	uint8_t getSpeed();
};

#endif /* INC_SERVOMOTOR_HPP_ */
