#include "DFRobot_DF2301Q.h"

DFRobot_DF2301Q_I2C DF2301Q;

void setup() {
  Serial.begin(115200);

  while (!DF2301Q.begin()) {
    Serial.println("Device not found, check connection...");
    delay(3000);
  }
  Serial.println("DF2301Q connected!");

  DF2301Q.setVolume(5);
  DF2301Q.setMuteMode(0);
  DF2301Q.setWakeTime(20);

  uint8_t wakeTime = DF2301Q.getWakeTime();
  Serial.print("WakeTime = ");
  Serial.println(wakeTime);

  // 웨이크업 음성 재생 (ID=1)
  Serial.println("Playing wake-up response...");
  DF2301Q.playByCMDID(1);
}

void loop() {
  uint8_t CMDID = DF2301Q.getCMDID();
  if (CMDID != 0) {
    Serial.print("Command detected! CMDID = ");
    Serial.println(CMDID);
  }
  delay(500);
}
