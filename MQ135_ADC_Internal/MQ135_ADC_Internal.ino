// ESP32-S3 GPIO4. Serial 115200. Masukan wajib melalui pembagi.
#include <Arduino.h>
#include <esp_arduino_version.h>
constexpr int ADC_PIN = 4;
constexpr float R_TOP=1000, R_BOTTOM=1000; // ohm
static_assert(R_TOP>0 && R_BOTTOM>0 && 5.25f*R_BOTTOM/(R_TOP+R_BOTTOM)<3.1f,
              "Periksa rasio pembagi");
uint32_t due;
int stepNo=-1;
float total=0, base=0;

void setup(){
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(ADC_PIN, ADC_ATTEN_DB_12);
  Serial.println("# ESP32-S3 ADC internal GPIO4");
  Serial.println("# s = mulai, x = batal. Pantau 1 Hz");
  Serial.println("# ms,fase,detik,raw,A0_V,AO_estimasi_V,delta_persen (A0_V = GPIO4, raw kosong)");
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
  uint32_t totalMillivolts = 0;
  for (int i = 0; i < 16; ++i) {
    totalMillivolts += analogReadMilliVolts(ADC_PIN);
  }
  const float v = totalMillivolts / 16000.0f;
  if(v>=3.10f || (stepNo>=0 && v<0.010f)){
    Serial.printf("# ERROR A0 %.5f V, cek pembagi dan catu\n",v);
    stepNo=-1;return;
  }
  const char* phase=stepNo<0?"PANTAU":stepNo<60?"DASAR":stepNo<160?"PAPAR":"PULIH";
  if(stepNo>=0 && stepNo<60){
    total+=v;
    if(stepNo==59) base=total/60;
  }
  Serial.printf("%lu,%s,%d,,%.6f,%.6f,", (unsigned long)now,phase,stepNo,
                v,v*(R_TOP+R_BOTTOM)/R_BOTTOM);
  if(stepNo>=60) Serial.printf("%.4f",100*(v/base-1));
  Serial.println();
  if(stepNo<0) return;
  ++stepNo;
  if(stepNo==55) Serial.println("# Siapkan objek, dekatkan saat PAPAR");
  if(stepNo==155) Serial.println("# Bersiap menjauhkan objek saat PULIH");
  if(stepNo==310){stepNo=-1;Serial.println("# SELESAI");}
}
