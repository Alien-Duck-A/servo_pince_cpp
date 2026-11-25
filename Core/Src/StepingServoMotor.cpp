/*
 * StepingServoMotor.cpp
 *
 *  Created on: Nov 24, 2026
 *      Author: davi
 */
#include "StepingServoMotor.h"


StepingServoMotor::StepingServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId)
	: ServoMotor(uartHandle, motorId)
{
}

StepingServoMotor::StepingServoMotor(UART_HandleTypeDef* uartHandle, UART_HandleTypeDef* debugger, uint8_t motorId)
	: ServoMotor(uartHandle, debugger, motorId)
{
}
bool StepingServoMotor::init(){
	if (!this->makeUnlimitedAngles()) return false;
	return this->ensureStepMode();
}

bool StepingServoMotor::ensureStepMode() {
  if (modeKnown_ && motorMode_ == ServoMode::Step) return true;
  return setMode(ServoMode::Step);
}


void StepingServoMotor::degToStepAndTurn(const int degree, uint16_t* stepsR, int8_t* turnsR) const{
	//minimum res angle == 0.087890625 == STEPS_PER_DEG_DEN/STEPS_PER_DEG_NUM -> inverse for deg to step
	static constexpr uint32_t STEPS_PER_DEG_NUM = 4096;
	static constexpr uint32_t STEPS_PER_DEG_DEN = 360;

	uint16_t deg = (degree % 360 < 0) ? uint16_t(-degree % 360): uint16_t(degree % 360);

	*stepsR = ((uint32_t)deg*STEPS_PER_DEG_NUM)/STEPS_PER_DEG_DEN;
	*turnsR = degree/360;
	return;
}
//should turn in direction based on sign and speed, with stop using speed
//speed should maybe be in % or have a helper function that calls with %
bool StepingServoMotor::stepRotate(uint16_t rpmSpeed, int16_t degree){
	if(rpmSpeed == 0) return false;

	if (rpmSpeed > MAX_RPM) rpmSpeed = MAX_RPM;

	if (!ensureStepMode()) return false;

	uint16_t steps;
	int8_t turns;
	uint16_t stepSpeed;

	degToStepAndTurn(degree, &steps, &turns);
	rpmToStepSpeed(rpmSpeed, &stepSpeed);

	if (steps == 0 && turns == 0) return false;

	uint32_t total = (uint32_t)(turns < 0 ? -turns : turns) * MAX_STEPS + steps;
	if (total > 0x7FFF) total = 0x7FFF; //tous les bits mis a un sauf plus grand pcq utilise pour signe

	uint16_t stepVal = (uint16_t)total;
	if (degree < 0) stepVal |= 0x8000; //pour indiquer direction counterclockwise

	uint8_t buf[6] = {
		(uint8_t)stepVal,
		(uint8_t)(stepVal >> 8),
		0x00,
		0x00,
		(uint8_t)stepSpeed,
		(uint8_t)(stepSpeed >> 8)
	};
	sendPacket(buildPacket(TARG_LOC_REG, buf, sizeof(buf), WRITE));
	if(!readAck(nullptr)) return false;
	uint8_t text[] = "rotating\r\n";
	this->sendUartMessage(text, sizeof(text));
	return true;
}

bool StepingServoMotor::stop(){
	uint8_t on = 0, off = 1;
	if(!this->sendPacket(buildPacket(TORQUE_REG, &off, 1, WRITE))) return false;
	if(!this->readAck(nullptr))return false;
	if(!this->sendPacket(buildPacket(TORQUE_REG, &on, 1, WRITE))) return false;
	if(!this->readAck(nullptr)) return false;

	uint8_t message[] = "Stopping\r\n";
	this->sendUartMessage(message, sizeof(message));
	return true;
}

