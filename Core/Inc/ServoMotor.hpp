/*
 * ServoMotor.h
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */

#ifndef INC_SERVOMOTOR_HPP_
#define INC_SERVOMOTOR_HPP_

#include "usart.h"
#include <stdio.h>

#define MAX_PACKET_LEN 32

enum class ServoMode : uint8_t {
	Position = 0, Speed = 1, Pwm = 2, Step = 3
};

struct Packet {
	uint8_t data[MAX_PACKET_LEN];//MAX_PACKET_LEN can be increased as needed
	uint8_t pLen = 0;
};

enum class MotorMode : uint8_t {
	POSITION = 0, SPEED = 1, PWM = 2, STEP = 3
};

class ServoMotor {
public:
	ServoMotor() = delete;
	ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId);
	~ServoMotor();
	bool init();

	bool rotate(uint16_t speed, int degree);

	void stop();
public:
	UART_HandleTypeDef *uHandle_ = nullptr;
	const uint8_t motorId_;
	ServoMode motorMode_;
	//Driver attribute tb determined
	Packet buildPacket(uint8_t MemAddr, const uint8_t *data, uint8_t nData, uint8_t Fun) const;
	bool sendPacket(const Packet& p) const;
	bool writeAndAck(const Packet& p) const;
	void rpmToStepSpeed(const uint16_t rpmSpeed, uint16_t* stepSpeedR);
	void degToStepAndTurn(const int degree, uint16_t* stepsR, int8_t* turnsR);
	int16_t bytesToInt(uint8_t low, uint8_t high) const;
	bool readTwoBytes(uint8_t MemAddr, int16_t &out) const;
	bool acknowledge() const;

	bool getMode(ServoMode &mode) const;
	bool setMode(ServoMode mode);

	bool getPosition(int16_t &pos) const;
	bool getSpeed(int16_t &speed) const;
	bool getCurrent(int16_t &current) const;

};

#endif /* INC_SERVOMOTOR_HPP_ */
