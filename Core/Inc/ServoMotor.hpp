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
	void rotate(uint16_t speed, uint16_t degree);
	void stop();
private:
	UART_HandleTypeDef *uHandle = nullptr;
	const uint8_t motorId;
	//Driver attribute tb determined
	void writeBuf(uint8_t MemAddr, uint8_t *nDat, uint8_t nLen, uint8_t Fun);

	int writeSCS(uint8_t* data, int len);
	int getPosition();
	int getSpeed();
	int getCurrent();
};

#endif /* INC_SERVOMOTOR_HPP_ */
