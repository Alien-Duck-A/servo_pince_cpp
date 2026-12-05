/*
 * ContinuousServoMotor.h
 *
 *  Created on: Nov 24, 2026
 *      Author: davi
 */

#ifndef INC_SPEEDSERVOMOTOR_H_
#define INC_SPEEDSERVOMOTOR_H_
#include "ServoMotor.hpp"

class SpeedServoMotor : public ServoMotor{
public:
	SpeedServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId);
	SpeedServoMotor(UART_HandleTypeDef* uartHandle, UART_HandleTypeDef* debugger, uint8_t motorId);
	bool init() override;
	bool speedRotate(int16_t rpmSpeed) override;
	bool stepRotate(uint16_t rpmSpeed, int16_t degree) override;
	bool stop() override;
private:
	bool ensureContinuousRotate();
};



#endif /* INC_SPEEDSERVOMOTOR_H_ */
