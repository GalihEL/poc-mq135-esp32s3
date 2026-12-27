// ESP32-S3 + ADS1115. Serial 115200. A0 harus lewat pembagi.
#include <Arduino.h>
#include <esp_arduino_version.h>
#include <Wire.h>
constexpr int SDA_PIN=8, SCL_PIN=9;
constexpr uint8_t ADDR=0x48;
constexpr float R_TOP=1000, R_BOTTOM=1000; // ohm
static_assert(R_TOP>0 && R_BOTTOM>0 && 5.25f*R_BOTTOM/(R_TOP+R_BOTTOM)<3.1f,
              "Periksa rasio pembagi");
uint32_t due;
int stepNo=-1;
float total=0, base=0;

bool readReg(uint8_t reg, uint16_t &out){
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  if(Wire.endTransmission()!=0 || Wire.requestFrom(ADDR, size_t(2))!=2) return false;
  out=uint16_t(Wire.read())<<8;
  out|=Wire.read();
  return true;
}

bool sample(int16_t &raw){
  // Single shot AIN0-GND, +/-4.096 V, 128 SPS, comparator off
  Wire.beginTransmission(ADDR);
  Wire.write(1); Wire.write(0xC3); Wire.write(0x83);
  if(Wire.endTransmission()!=0) return false;
  for(int i=0;i<20;i++){
    delay(2);
    uint16_t cfg, value;
    if(!readReg(1,cfg) || (cfg&0x7fff)!=0x4383) return false;
    if(cfg&0x8000){
      if(!readReg(0,value)) return false;
      raw=(int16_t)value;
      return true;
    }
  }
  return false;
}

void setup(){
  Serial.begin(115200);
  Serial.printf("# Arduino-ESP32 %d.%d.%d, SDA=%d SCL=%d\n",
                ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR,
                ESP_ARDUINO_VERSION_PATCH, SDA_PIN, SCL_PIN);
  while(!Wire.begin(SDA_PIN, SCL_PIN, 100000)){
    Serial.println("# ERROR inisialisasi I2C, periksa GPIO8 dan GPIO9");
    delay(2000);
  }
  Wire.setTimeOut(50);
  Serial.println("# s = mulai, x = batal. Pantau 1 Hz");
  Serial.println("# ms,fase,detik,raw,A0_V,AO_estimasi_V,delta_persen");
  due=millis();
}

void loop(){
  while(Serial.available()){
    int c=Serial.read();
    if(c=='x'){stepNo=-1;Serial.println("# BATAL");}
    if(c=='s' && stepNo<0){
      total=base=0;stepNo=0;due=millis();
      Serial.println("# MULAI");
    }
  }
  uint32_t now=millis();
  if((int32_t)(now-due)<0){delay(1);return;}
  if(now-due>250 && stepNo>=0){
    Serial.println("# ERROR jeda sampling");stepNo=-1;
  }
  due=(now-due>250?now:due)+1000;
  int16_t raw;
  if(!sample(raw)){Serial.println("# ERROR ADS1115 0x48");stepNo=-1;return;}
  float v=raw*0.000125f;
  if(v>=3.10f || (stepNo>=0 && v<0.010f)){
    Serial.printf("# ERROR A0 %.5f V, cek pembagi dan catu\n",v);
    stepNo=-1;return;
  }
  const char* phase=stepNo<0?"PANTAU":stepNo<60?"DASAR":stepNo<160?"PAPAR":"PULIH";
  if(stepNo>=0 && stepNo<60){
    total+=v;
    if(stepNo==59) base=total/60;
  }
  Serial.printf("%lu,%s,%d,%d,%.6f,%.6f,", (unsigned long)now,phase,stepNo,raw,
                v,v*(R_TOP+R_BOTTOM)/R_BOTTOM);
  if(stepNo>=60) Serial.printf("%.4f",100*(v/base-1));
  Serial.println();
  if(stepNo<0) return;
  ++stepNo;
  if(stepNo==55) Serial.println("# Siapkan objek, dekatkan saat PAPAR");
  if(stepNo==155) Serial.println("# Bersiap menjauhkan objek saat PULIH");
  if(stepNo==310){stepNo=-1;Serial.println("# SELESAI");}
}
