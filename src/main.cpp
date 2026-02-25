#include <Arduino.h>

#define REED_PIN 2      

const uint8_t MAGNET_COUNT = 12;  
unsigned long MEASUREMENT_INTERVAL =300;  
volatile unsigned long pulseCount = 0;  
unsigned long lastMeasureTimeReed = 0;
unsigned long lastTime = 0;
unsigned long minPulseGap= 6000;
unsigned long pulses;

int i=0;
float s= 0.0, m= 0.0;
float y= 0.0;
void  reedISR() {

  unsigned long now= micros();
  if (now- lastTime > minPulseGap){
    pulseCount++;   
    lastTime= now;

    }  
  }

void setup() {
    Serial.begin(9600);

    pinMode(REED_PIN, INPUT);  
    attachInterrupt(digitalPinToInterrupt(REED_PIN), reedISR, FALLING);

    lastMeasureTimeReed = millis();
    Serial.println("RPM Measurement Started...");
}

void loop() {

    unsigned long now = millis();

  if (now- lastMeasureTimeReed> MEASUREMENT_INTERVAL){
        // Copy & reset pulse count safely
        if (i >=0 && i< 3){
        noInterrupts();
        pulses = pulseCount;
        pulseCount = 0;
        interrupts();
        }
        else if(i== 3){
          i= 0;
          m= s;
          s= 0;
        }
        float x= m/3;

        if (x< 100){
          MEASUREMENT_INTERVAL= 300;
          minPulseGap= 6000;
          y= 22.14;

        }
        else if(x>100 && x<200){
          MEASUREMENT_INTERVAL= 300;
          minPulseGap= 6000;
          y= 22.48;
        }
        else if (x< 220){
          MEASUREMENT_INTERVAL= 300;
          minPulseGap= 6000;
          y= 21.71;

        }
        else if (x> 220){
          MEASUREMENT_INTERVAL= 300;
          minPulseGap= 5000;
          y= 22.575;

        }
        float rps = (float)pulses / (MEASUREMENT_INTERVAL / 1000.0);
        float rpm = (rps * y) / MAGNET_COUNT;
        i++;
        s=s+ rpm;
        Serial.print("   RPM: ");
        Serial.println(x);

        lastMeasureTimeReed = now;
      }
}
