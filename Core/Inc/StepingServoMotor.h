/*
 * StepingServoMotor.h
 *
 *  Created on: Nov 24, 2026
 *      Author: davi
 */

#ifndef INC_STEPINGSERVOMOTOR_H_
#define INC_STEPINGSERVOMOTOR_H_

#include "ServoMotor.hpp"

class StepingServoMotor : public ServoMotor{
public:
	StepingServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId);
	StepingServoMotor(UART_HandleTypeDef* uartHandle, UART_HandleTypeDef* debugger, uint8_t motorId);
	bool init() override;
	bool speedRotate(int16_t speed) override;//should do nothing and return false
	bool stepRotate(uint16_t speed, int16_t degree) override;
	bool stop() override; //stops with torque (probably not ideal)

private:
	bool ensureStepMode();
	void degToStepAndTurn(const int degree, uint16_t* stepsR, int8_t* turnsR) const;
};

#endif /* INC_STEPINGSERVOMOTOR_H_ */
