/*
 * ServoMotor.cpp
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */

#include <ServoMotor.hpp>
#include

ServoMotor::ServoMotor(UART_HandleTypeDef* uartHandle) : uHandle(uartHandle), motorId()
{
	// TODO Auto-generated constructor stub
	//read ID from memory and set motor
}

ServoMotor::~ServoMotor() {
	// TODO Auto-generated destructor stub
}

