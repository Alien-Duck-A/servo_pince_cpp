/*
 * ServoMotor.cpp
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */

#include <ServoMotor.hpp>


ServoMotor::ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t id) : uHandle(uartHandle), motorId(id)
{
	// TODO Auto-generated constructor stub
}

void ServoMotor::rotate(int speed, int degree){
	degree %= 360;
	int steps = (degree*537)/2500;//less than 5 steps not possible
	int targetPosi = ReadPos((int)this->motorId) + steps;
	uint16_t targetPos = ( targetPosi > 0) ? (uint16_t)targetPosi : (uint16_t)-targetPosi;
	uint16_t actualSpeed = (uint16_t)speed;

	WritePos(this->motorId, )
}

int ServoMotor::getCurrent(){
	return ReadCurrent((int)this->motorId);
}

ServoMotor::~ServoMotor() {
	// TODO Auto-generated destructor stub
}

