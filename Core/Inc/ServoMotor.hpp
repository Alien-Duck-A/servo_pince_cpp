/*
 * ServoMotor.h
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */
#include "usart.h"
#include <stdio.h>
#include <cstdlib>

#ifndef INC_SERVOMOTOR_HPP_
#define INC_SERVOMOTOR_HPP_
#define MAX_PACKET_LEN 32
#define READ 0x02
#define WRITE 0x03

#define MAX_ANGLE 360
#define MAX_STEPS 4096
#define MAX_RPM 50
#define MAX_STEP_PER_S 3400

#define TORQUE_REG 0x28
#define OPER_SPE_REG 0x2E //2 bytes
#define TARG_LOC_REG 0x2A
#define CURR_LOC_REG 0x38
#define CURR_SPE_REG 0x3A
#define CURR_CUR_REG 0x45
#define MODE_REG 0x21
#define LOCK_REG 0x37

enum class ServoMode : uint8_t {
	Position = 0, Speed = 1, Pwm = 2, Step = 3
};

struct Packet {
	uint8_t data[MAX_PACKET_LEN];//can be increased as needed
	uint8_t pLen = 0;
};

class ServoMotor {
public:
	ServoMotor() = delete;
	ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t motorId);
	ServoMotor(UART_HandleTypeDef* uartHandle, UART_HandleTypeDef* debugger, uint8_t motorId);
	~ServoMotor();
	bool init();
	bool rotate(uint16_t speed, int16_t degree);
	bool stop();
public:
	bool modeKnown_ = false;
	UART_HandleTypeDef *uHandle_ = nullptr;
	UART_HandleTypeDef *messageHandle_ = nullptr;
	const uint8_t motorId_;
	ServoMode motorMode_;
	//Driver attribute tb determined
	void sendUartMessage(const uint8_t* text, uint8_t len) const;
	void printPacket(const Packet& p) const;
	Packet buildPacket(uint8_t MemAddr, const uint8_t *data, uint8_t nData, uint8_t Fun) const;
	bool sendPacket(const Packet& p) const;
	void rpmToStepSpeed(const uint16_t rpmSpeed, uint16_t* stepSpeedR);
	void degToStepAndTurn(const int degree, uint16_t* stepsR, int8_t* turnsR);
	int16_t bytesToInt(uint8_t low, uint8_t high) const;
	bool readTwoBytes(uint8_t MemAddr, int16_t &out) const;
	bool ensureStepMode();
	bool makeUnlimitedAngles();
	bool readAck(uint8_t* error = nullptr) const;

	bool getMode(ServoMode &mode) const;
	bool setMode(ServoMode mode);

	bool getPosition(int16_t &pos) const;
	bool getSpeed(int16_t &speed) const;
	bool getCurrent(int16_t &current) const;

};

#endif /* INC_SERVOMOTOR_HPP_ */
