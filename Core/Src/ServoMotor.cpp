/*
 * ServoMotor.cpp
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */

#include <ServoMotor.hpp>

#define READ 0x02
#define WRITE 0x03

#define MAX_ANGLE 360
#define MAX_STEPS 4096
#define MAX_RPM 50
#define MAX_STEP_PER_S 3400

#define OPER_SPE_REG 0x2E //2 bytes
#define TARG_LOC_REG 0x2A
#define CURR_LOC_REG 0x38
#define CURR_SPE_REG 0x3A
#define CURR_CUR_REG 0x45

#define MODE_REG 0x21
#define LOCK_REG 0x37




ServoMotor::ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t id) : uHandle_(uartHandle), motorId_(id)
{
	this->setMode(ServoMode::Step);
	this->motorMode_ = ServoMode::Step;
}

int16_t ServoMotor::bytesToInt(uint8_t low, uint8_t high) const {
	uint16_t raw = (uint16_t(high) << 8) | low;
	int16_t rInt = raw & 0x7FFF;
	return (raw & 0x8000) ? -rInt : rInt;
}

bool ServoMotor::setOperationMode(MotorMode mode){
	uint8_t m = static_cast<uint8_t>(mode);
	return writeAndAck(buildPacket(OPER_MOD_REG, &m, 1, WRITE));
}


void ServoMotor::degToStepAndTurn(const int degree, uint16_t* stepsR, int8_t* turnsR){
	//minimum res angle == 0.087890625 == MAX_ANGLE/MAX_STEPS -> inverse for deg to step

	uint16_t deg = (degree % MAX_ANGLE < 0) ? uint16_t(-degree % MAX_ANGLE): uint16_t(degree % MAX_ANGLE);

	*stepsR = ((uint32_t)deg*MAX_STEPS)/MAX_ANGLE;
	*turnsR = degree/MAX_ANGLE;
	return;
}

void ServoMotor::rpmToStepSpeed(const uint16_t rpmSpeed, uint16_t* stepSpeedR){
	static constexpr uint8_t ratio = MAX_STEP_PER_S/MAX_RPM;
	*stepSpeedR = rpmSpeed * ratio;
	return;
}


bool ServoMotor::rotate(uint16_t rpmSpeed, int degree){

	uint16_t steps = 0, stepSpeed = 0;
	int8_t turns = 0;

	bool success = false;
	if (motorMode_ != ServoMode::Step){
		success = setMode(ServoMode::Step);
		if (success)motorMode_ = ServoMode::Step;
		else return false;
	}

	if (rpmSpeed > MAX_RPM) rpmSpeed = MAX_RPM;

	degToStepAndTurn(degree, &steps, &turns);
	rpmToStepSpeed(rpmSpeed, &stepSpeed);

	if (stepSpeed == 0 || (steps == 0 && turns == 0)) return false;

	// Total move size in steps (magnitude only)
	uint32_t total = (uint32_t)(turns < 0 ? -turns : turns) * MAX_STEPS + steps;
	if (total > 0x7FFF) total = 0x7FFF;              // 15-bit magnitude (~8 turns max)

	// Step mode: bit 15 = direction
	uint16_t stepVal = (uint16_t)total;
	if (degree < 0) stepVal |= 0x8000;

	// 6 bytes starting at 0x2A: steps, time, speed (low byte first)
	uint8_t buf[6] = {
		(uint8_t)(stepVal & 0xFF),   (uint8_t)(stepVal >> 8),    // 0x2A steps
		0x00,                        0x00,                       // 0x2C time = 0 (use speed)
		(uint8_t)(stepSpeed & 0xFF), (uint8_t)(stepSpeed >> 8)   // 0x2E speed
	};

	sendPacket(buildPacket(TARG_LOC_REG, buf, sizeof(buf), WRITE));
	return true;

}


//sets speed to 0 and mode to stepMode
void ServoMotor::stop(){
	bool success = false;
	if (motorMode_ != ServoMode::Step){
		success = setMode(ServoMode::Step);
		if (success)motorMode_ = ServoMode::Step;
		else return;
	}
	uint8_t speed[2] = {0x00, 0x00};
	Packet p = buildPacket(OPER_SPE_REG, speed, 2, WRITE);

	sendPacket(p);
	return;
}

bool ServoMotor::getMode(ServoMode &mode) const {
	int16_t raw;
	if (!readTwoBytes(MODE_REG, raw)) return false;
	mode = static_cast<ServoMode>(raw & 0xFF);
	return true;
}

bool ServoMotor::setMode(ServoMode mode){
	ServoMode current;
	if (getMode(current) && current == mode) return true;

	uint8_t unlock = 0, lock = 1, value = (uint8_t)mode;

	sendPacket(buildPacket(LOCK_REG, &unlock, 1, WRITE));
	HAL_Delay(5);
	sendPacket(buildPacket(MODE_REG, &value, 1, WRITE));
	HAL_Delay(5);
	sendPacket(buildPacket(LOCK_REG, &lock, 1, WRITE));
	HAL_Delay(5);

	// Read back to confirm
	return getMode(current) && current == mode;
}

bool ServoMotor::getPosition(int16_t &pos) const {
	if(!readTwoBytes(CURR_LOC_REG, pos)) return false;
	return true;
}

bool ServoMotor::getSpeed(int16_t &speed) const{
	if(!readTwoBytes(CURR_SPE_REG, speed)) return false;
	return true;
}

bool ServoMotor::getCurrent(int16_t &current) const{
	if(!readTwoBytes(CURR_CUR_REG, current)) return false;
	return true;
}

bool ServoMotor::readTwoBytes(uint8_t MemAddr, int16_t &out) const {
	uint8_t count = 2;
	Packet p = buildPacket(MemAddr, &count, 1, READ);

	this->sendPacket(p);

	HAL_HalfDuplex_EnableReceiver(uHandle_);
	__HAL_UART_CLEAR_OREFLAG(uHandle_);
	__HAL_UART_FLUSH_DRREGISTER(uHandle_);

	Packet rPac{};
	uint8_t *rx = rPac.data;
	if (HAL_UART_Receive(this->uHandle_, rPac.data, 8, 1000) != HAL_OK){
		return false;
	}
	if (rPac.data[0] != 0xff || rPac.data[1] != 0xff) {
			return false; }
	uint8_t sum = rx[2] + rx[3] + rx[4] + rx[5] + rx[6];
	if (uint8_t(~sum) != rx[7]) return false;
	else{
		out = bytesToInt(rPac.data[5], rPac.data[6]);
		return true;
	}
}

bool ServoMotor::writeAndAck(const Packet& p) const{
	if (p.pLen == 0) return false;

	__HAL_UART_CLEAR_OREFLAG(this->uHandle_);
	__HAL_UART_FLUSH_DRREGISTER(this->uHandle_);
	sendPacket(p);

	uint8_t rx[6];
	if(HAL_UART_Receive(this->uHandle_, rx, sizeof(rx), 20) != HAL_OK) return false;

	if (rx[0] != 0xFF || rx[1] != 0xFF) return false;
	if (rx[2] != motorId_ || rx[3] != 2) return false;
	if (uint8_t(~(rx[2] + rx[3] + rx[4])) != rx[5]) return false;
	return rx[4] == 0;		// 0 = no error flags
}

Packet ServoMotor::buildPacket(uint8_t MemAddr, const uint8_t *data, uint8_t nData, uint8_t Fun) const {
	uint8_t msgLen = 2;
	Packet pac{};

	if (nData > 0 && data == nullptr) return pac;
	if (nData + 7u > MAX_PACKET_LEN)    return pac;

	pac.data[0] = 0xff;
	pac.data[1] = 0xff;
	pac.data[2] = this->motorId_;
	pac.data[4] = Fun;

	if(data){
		msgLen += nData + 1;
		pac.data[3] = msgLen;
		pac.data[5] = MemAddr;
		pac.pLen = 6;

	}else{
		pac.data[3] = msgLen;
		pac.pLen = 5;
	}
	uint8_t sum = this->motorId_ + pac.data[3] + Fun;
	if (data) sum += MemAddr;
	uint8_t i = pac.pLen;

	for (uint8_t k = 0; k < nData; ++k) {
		pac.data[i++] = data[k];
		sum += data[k];
	}
	pac.data[i++] = ~sum;
	pac.pLen = i;
	return pac;
}

bool ServoMotor::sendPacket(const Packet& p) const {
	if (this->uHandle_ == nullptr || p.pLen == 0) return false;


	HAL_HalfDuplex_EnableTransmitter(uHandle_);
	HAL_UART_Transmit(this->uHandle_, p.data, p.pLen, 50);
}

ServoMotor::~ServoMotor() {
	// TODO Auto-generated destructor stub
}

