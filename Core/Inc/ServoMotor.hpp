/*
 * ServoMotor.h
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */
#include "usart.h"
#include "INST.h"
#include "SCS.h"
#include "SCSCL.h"
#include "SMS_STS.h"
#include "HLS.h"
#include <stdio.h>

#ifndef INC_SERVOMOTOR_HPP_
#define INC_SERVOMOTOR_HPP_

class ServoMotor {
public:
	ServoMotor() = delete;
	ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId);
	~ServoMotor();
	void rotate(int speed, int degree);
	void stop();
private:
	UART_HandleTypeDef *uHandle = nullptr;
	const uint8_t motorId;
	//Driver attribute tb determined

	int getPosition();
	int getSpeed();
	int getCurrent();
};

#endif /* INC_SERVOMOTOR_HPP_ */
