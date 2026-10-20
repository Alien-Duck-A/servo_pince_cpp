/*
 * ServoMotor.cpp
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */

#include <ServoMotor.hpp>
#define MAX_ANGLE 220
#define MAX_STEPS 1024
#define MAX_RPM 54
#define MAX_STEP_PER_S 1500

#define TAR_LOCAT_ADD 0x2A
#define RUN_SPEED_ADD 0x2E
#define CUR_LOCAT_ADD 0x38
#define CUR_SPEED_ADD 0x3A
#define CUR_VOLT_ADD 0x3E


// 2 bytes for runtime, 2 for run speed, 2 for current location, 2 current speed, 2 current load, 2 voltage
static uint8_t Mem[SCSCL_PRESENT_CURRENT_H-SCSCL_PRESENT_POSITION_L+1];//70-56+1 to find size to hold all elements in telemetry registers


ServoMotor::ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t id) : uHandle(uartHandle), motorId(id)
{
	// TODO Auto-generated constructor stub
}

void ServoMotor::rotate(uint16_t rpmSpeed, uint16_t degree){
	degree %= MAX_ANGLE;
	uint16_t targetPos = (degree*2500)/537 % MAX_STEPS;
	uint16_t stepSpeed = rpmSpeed*MAX_STEP_PER_S/MAX_RPM;

	//WritePos(this->motorId, targetPos, 0, stepSpeed);
	Mem[]
}

void ServoMotor::stop(){
	Mem[2] = 0x00;
	Mem[3] = 0x00;
	this->writeBuf(RUN_SPEED_ADD, Mem, 2, INST_WRITE);
}

int ServoMotor::getPosition(){
	return ReadPos((int)this->motorId);
}

int ServoMotor::getSpeed(){
	return ReadSpeed((int)this->motorId);
}

int ServoMotor::getCurrent(){
	return ReadCurrent((int)this->motorId);
}

void ServoMotor::writeBuf(uint8_t MemAddr, uint8_t *nDat, uint8_t nLen, uint8_t Fun){
	uint8_t i;
	uint8_t msgLen = 2;
	uint8_t bBuf[6];
	uint8_t CheckSum = 0;
	bBuf[0] = 0xff;
	bBuf[1] = 0xff;
	bBuf[2] = this->motorId;
	bBuf[4] = Fun;
	if(nDat){
		msgLen += nLen + 1;
		bBuf[3] = msgLen;
		bBuf[5] = MemAddr;
		writeSCS(bBuf, 6);

	}else{
		bBuf[3] = msgLen;
		writeSCS(bBuf, 5);
	}
	CheckSum = this->motorId + msgLen + Fun + MemAddr;
	if(nDat){
		for(i=0; i<nLen; i++){
			CheckSum += nDat[i];
		}
		writeSCS(nDat, nLen);
	}
	CheckSum = ~CheckSum;
	writeSCS(&CheckSum, 1);
}
int ServoMotor::writeSCS(uint8_t* data, int len){
	if (data == nullptr){
		return 0;
	}
	HAL_UART_Transmit(this->uHandle, nDat, (uint16_t)nLen, 100);
	return 1;
}

ServoMotor::~ServoMotor() {
	// TODO Auto-generated destructor stub
}

