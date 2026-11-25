/*
 * SpeedServoMotor.cpp
 *
 *  Created on: Nov 24, 2026
 *      Author: davi
 */
#include "SpeedServoMotor.h"

SpeedServoMotor::SpeedServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId)
	: ServoMotor(uartHandle, motorId)
{
}

SpeedServoMotor::SpeedServoMotor(UART_HandleTypeDef* uartHandle, UART_HandleTypeDef* debugger, uint8_t motorId)
	: ServoMotor(uartHandle, debugger, motorId)
{
}

bool SpeedServoMotor::init(){
	return this->ensureContinuousRotate();
}

bool SpeedServoMotor::ensureContinuousRotate(){
	if (modeKnown_ && motorMode_ == ServoMode::Speed) return true;
	return setMode(ServoMode::Speed);
}

bool SpeedServoMotor::speedRotate(int16_t rpmSpeed){
	if(rpmSpeed == 0) return false;

	uint16_t magSpeed = 0;
	bool clockwise = true;
	if (rpmSpeed > MAX_RPM) rpmSpeed = MAX_RPM;
	else if (rpmSpeed < -MAX_RPM) rpmSpeed = -MAX_RPM;
	if(rpmSpeed < 0) {
		magSpeed = -rpmSpeed;
		clockwise = false;
	}
	else magSpeed = rpmSpeed;


	if(!this->ensureContinuousRotate()) return false;

	uint16_t stepSpeedR = 0;
	this->rpmToStepSpeed(uint16_t(magSpeed), &stepSpeedR);
	if(!clockwise) stepSpeedR |= 0x8000;
	uint8_t* lowerByte = reinterpret_cast<uint8_t*>(&stepSpeedR);
	this->sendPacket(this->buildPacket(OPER_SPE_REG, lowerByte, 2, WRITE));

	if(!this->readAck(nullptr)) return false;
	uint8_t text[] = "rotating\r\n";
	this->sendUartMessage(text, sizeof(text));
	return true;
}

bool SpeedServoMotor::stepRotate(uint16_t rpmSpeed, int16_t degree){
	return false;
}

bool SpeedServoMotor::stop(){
	const uint8_t targSpeed[] = {0x00, 0x00};
	this->sendPacket(this->buildPacket(OPER_SPE_REG, targSpeed, sizeof(targSpeed), WRITE));
	return this->readAck(nullptr);
}


