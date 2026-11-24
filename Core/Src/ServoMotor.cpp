/*
 * ServoMotor.cpp
 *
 *  Created on: Oct 15, 2026
 *      Author: davi
 */

#include <ServoMotor.hpp>
#include <DebugPrinter.hpp>



ServoMotor::ServoMotor(UART_HandleTypeDef* uartHandle, uint8_t id) : uHandle_(uartHandle), motorId_(id)
{
}

ServoMotor::ServoMotor(UART_HandleTypeDef* uartHandle, UART_HandleTypeDef* debugger, uint8_t id) :
		uHandle_(uartHandle), messageHandle_(debugger), motorId_(id)
{
}

void ServoMotor::sendUartMessage(const uint8_t* text, uint8_t len) const{
	if (this->messageHandle_ == nullptr) return;
	HAL_UART_Transmit(this->messageHandle_, text, len,100);
}

void ServoMotor::printPacket(const Packet &p) const {
	sendUartMessage(p.data,p.pLen);
}

int16_t ServoMotor::bytesToInt(uint8_t low, uint8_t high) const {
    return (int16_t)((high << 8) | low);
}

bool ServoMotor::init() {
	if (!makeUnlimitedAngles()) return false;
	return ensureStepMode();
}

bool ServoMotor::ensureStepMode() {
  if (modeKnown_ && motorMode_ == ServoMode::Step) return true;
  return setMode(ServoMode::Step);
}

bool ServoMotor::makeUnlimitedAngles(){
	uint8_t data[] = {0x00, 0x00, 0x00, 0x00};
	Packet p = this->buildPacket(0x9, data, sizeof(data), WRITE);
	return this->sendPacket(p);
}

void ServoMotor::degToStepAndTurn(const int degree, uint16_t* stepsR, int8_t* turnsR){
	//minimum res angle == 0.087890625 == STEPS_PER_DEG_DEN/STEPS_PER_DEG_NUM -> inverse for deg to step
	static constexpr uint32_t STEPS_PER_DEG_NUM = 4096;
	static constexpr uint32_t STEPS_PER_DEG_DEN = 360;

	uint16_t deg = (degree % 360 < 0) ? uint16_t(-degree % 360): uint16_t(degree % 360);

	*stepsR = ((uint32_t)deg*STEPS_PER_DEG_NUM)/STEPS_PER_DEG_DEN;
	*turnsR = degree/360;
	return;
}

void ServoMotor::rpmToStepSpeed(const uint16_t rpmSpeed, uint16_t* stepSpeedR){
	static constexpr uint8_t ratio = MAX_STEP_PER_S/MAX_RPM;
	*stepSpeedR = rpmSpeed * ratio;
	return;
}

bool ServoMotor::rotate(uint16_t rpmSpeed, int16_t degree){
	uint16_t steps = 0, stepSpeed = 0;
	int8_t turns = 0;
	if(rpmSpeed == 0) return false;

	if (rpmSpeed > MAX_RPM) rpmSpeed = MAX_RPM;

	if (!ensureStepMode()) return false;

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


//sets speed to 0 and mode to stepMode
bool ServoMotor::stop(){
	uint8_t on = 0, off = 1;
	if(!this->sendPacket(buildPacket(TORQUE_REG, &off, 1, WRITE))) return false;
	if(!this->readAck(nullptr))return false;
	if(!this->sendPacket(buildPacket(TORQUE_REG, &on, 1, WRITE))) return false;
	if(!this->readAck(nullptr)) return false;

	uint8_t message[] = "Stopping\r\n";
	this->sendUartMessage(message, sizeof(message));
	return true;
}



bool ServoMotor::getMode(ServoMode &mode) const {
	int16_t raw;
	if (!readTwoBytes(MODE_REG, raw)) return false;
	mode = static_cast<ServoMode>(raw & 0xFF);
	uint8_t rawBytes = (raw & 0xff) + 48;
	sendUartMessage(&rawBytes, sizeof(rawBytes));
	return true;
}

bool ServoMotor::setMode(ServoMode mode){
	ServoMode current;
	if (getMode(current) && current == mode) {
	  motorMode_ = mode;
	  modeKnown_ = true;
	  return true;
	}

	modeKnown_ = false;

	uint8_t unlock = 0, lock = 1, value = (uint8_t)mode;

	sendPacket(buildPacket(LOCK_REG, &unlock, 1, WRITE));
	HAL_Delay(5);
	sendPacket(buildPacket(MODE_REG, &value, 1, WRITE));
	HAL_Delay(5);
	sendPacket(buildPacket(LOCK_REG, &lock, 1, WRITE));
	HAL_Delay(5);

	if (getMode(current) && current == mode) {
	      motorMode_ = mode;
	      modeKnown_ = true;
	      return true;
	    }
	return false;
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
	char buf[32];
	uint8_t vals[3];
	int16_t copy = current;
	bool negative = current & 0x8000;
//	for (uint8_t i = 0; i < 3; i++){
//		vals[i] = std::abs(copy % 10) + 48;
//		copy /= 10;
//	}
	uint8_t len = snprintf(buf, sizeof(buf), "Current: %d\r\n", (int*)current);
	sendUartMessage((uint8_t*)buf, len);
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
	if (HAL_UART_Receive(this->uHandle_, rPac.data, 8, 30) != HAL_OK){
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

bool ServoMotor::readAck(uint8_t* error) const {
  HAL_HalfDuplex_EnableReceiver(uHandle_);
  __HAL_UART_CLEAR_OREFLAG(uHandle_);
  __HAL_UART_FLUSH_DRREGISTER(uHandle_);

  uint8_t rx[6];
  if (HAL_UART_Receive(uHandle_, rx, sizeof(rx), 20) != HAL_OK) return false;

  if (rx[0] != 0xFF || rx[1] != 0xFF) return false;   // header
  if (rx[2] != motorId_)              return false;   // reply from the right servo
  if (rx[3] != 0x02)                  return false;   // LEN = ERR + CHK

  uint8_t sum = rx[2] + rx[3] + rx[4];
  if (uint8_t(~sum) != rx[5]) return false;           // checksum

  if (error) *error = rx[4];
  return rx[4] == 0;                                  // 0 = no error reported
}

bool ServoMotor::sendPacket(const Packet& p) const {
	if (this->uHandle_ == nullptr || p.pLen == 0) return false;

	HAL_HalfDuplex_EnableTransmitter(uHandle_);
	return HAL_UART_Transmit(this->uHandle_, p.data, p.pLen, 50) == HAL_OK;
}

ServoMotor::~ServoMotor() {
	// TODO Auto-generated destructor stub
}

