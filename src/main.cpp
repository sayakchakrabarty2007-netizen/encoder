/*
 * REED SWITCH RPM MEASUREMENT SYSTEM
 * 
 * Purpose: Measure motor RPM using a reed switch sensor with magnetic pulse detection
 * Method: Count magnetic pulses (12 magnets on motor shaft) and calculate RPM
 * Calibration: Adaptive debouncing based on detected speed range
 *
 * Hardware: Reed switch on digital pin 2 (Arduino Uno)
 *            12 magnets on motor shaft (1 pulse per revolution / 12)
 * Output: Serial at 9600 baud with real-time RPM values
 * 
 * Key Features:
 *   - Interrupt-based pulse counting (no blocking)
 *   - Adaptive debouncing for accuracy across speed ranges
 *   - 3-sample moving average to smooth RPM readings
 *   - Measurement intervals: 300ms default (faster at high speed)
 */

#include <Arduino.h>

// ===== PIN & CONFIGURATION =====
#define REED_PIN 2          // Interrupt pin for reed switch pulses

// ===== SENSOR CALIBRATION =====
const uint8_t MAGNET_COUNT = 12;          // Number of magnets on motor shaft
unsigned long MEASUREMENT_INTERVAL = 300;  // Time window for RPM calculation (ms)  

// ===== GLOBAL VARIABLES =====
// Pulse counting and timing
volatile unsigned long pulseCount = 0;      // Counter for magnetic pulses (volatile = interrupt-safe)
unsigned long lastMeasureTimeReed = 0;      // Timestamp of last RPM calculation
unsigned long lastTime = 0;                 // Timestamp of last valid pulse (for debouncing)
unsigned long minPulseGap = 6000;           // Minimum time between pulses (µs) - adaptive debouncing
volatile unsigned long pulses;              // Pulses in current measurement interval

// ===== MOVING AVERAGE & CALIBRATION =====
// Processing variables for 3-sample average and speed-adaptive calibration
int i = 0;                                  // Sample counter (0-2, then reset)
float s = 0.0;                              // Running sum for averaging
float m = 0.0;                              // Moving average result
float y = 0.0;                              // Calibration factor (speed-dependent)

// ===== INTERRUPT SERVICE ROUTINE: REED SWITCH =====
/**
 * ISR triggered on falling edge of reed switch output
 * Counts pulses using adaptive debouncing based on pulse gap timing
 * Debouncing adapts automatically: faster motor = shorter minimum gap
 */
void reedISR() {
  unsigned long now = micros();              // Current timestamp (microseconds)
  
  // Debounce logic: only count pulse if enough time has passed since last pulse
  // minPulseGap varies: 6ms @ slow speeds, 5ms @ high speeds
  // This prevents false counts from electrical noise/contact bounce
  if (now - lastTime > minPulseGap) {
    pulseCount++;                           // Increment valid pulse counter
    lastTime = now;                         // Update timestamp for next debounce check
  }
}

void setup() {
  // ===== SERIAL COMMUNICATION =====
  Serial.begin(9600);  // 9600 baud for serial monitoring

  // ===== REED SWITCH PIN SETUP =====
  pinMode(REED_PIN, INPUT);  // Configure reed switch pin as digital input
  
  // Attach interrupt on falling edge (switch closes = LOW transition)
  // FALLING: trigger when pin goes from HIGH to LOW
  attachInterrupt(digitalPinToInterrupt(REED_PIN), reedISR, FALLING);

  // ===== INITIALIZATION =====
  lastMeasureTimeReed = millis();
  Serial.println("RPM Measurement Started...");
}

void loop() {
  unsigned long now = millis();  // Current time in milliseconds

  // ===== MEASUREMENT INTERVAL CHECK =====
  // Calculate RPM every MEASUREMENT_INTERVAL milliseconds (default 300ms)
  if (now - lastMeasureTimeReed > MEASUREMENT_INTERVAL) {
    
    // ===== STEP 1: COLLECT PULSE COUNT (3-sample averaging) =====
    // Collect 3 independent RPM measurements for moving average
    if (i >= 0 && i < 3) {
      // Disable interrupts to safely read volatile pulseCount
      // (prevents ISR from modifying while we're reading)
      noInterrupts();
      pulses = pulseCount;      // Copy current pulse count  
      pulseCount = 0;           // Reset for next measurement interval
      interrupts();
      
      // Accumulate RPM values for averaging
      // (actual RPM calculation deferred until 3 samples collected)
    }
    
    // ===== STEP 2: CALCULATE MOVING AVERAGE (every 3 samples) =====
    else if (i == 3) {
      i = 0;              // Reset sample counter
      m = s;              // Use sum from 3 samples as average
      s = 0;              // Clear accumulator for next batch
    }
    
    // ===== STEP 3: ADAPTIVE DEBOUNCING BASED ON SPEED =====
    // Adjust timing parameters based on detected speed to optimize accuracy
    float x = m / 3;    // Calculate moving average RPM from 3-sample sum
    
    // Speed-dependent calibration: different motors have different pulse characteristics
    // Lower minPulseGap at high speeds = sensitive to nearby pulses (correct for speed)
    // Higher minPulseGap at low speeds = blanks out noise better
    
    if (x < 100) {
      // Slow speed: 100 RPM = 0.8 pulses/ms
      MEASUREMENT_INTERVAL = 300;  // Longer window to collect more pulses
      minPulseGap = 6000;     // 6ms debounce (conservative)
      y = 22.14;              // Calibration factor for this speed range
    }
    else if (x > 100 && x < 200) {
      // Medium-low speed: 100-200 RPM
      MEASUREMENT_INTERVAL = 300;
      minPulseGap = 6000;     // 6ms debounce
      y = 22.48;              // Slightly different cal factor
    }
    else if (x < 220) {
      // Medium speed: 200-220 RPM
      MEASUREMENT_INTERVAL = 300;
      minPulseGap = 6000;     // 6ms debounce
      y = 21.71;              // Speed-specific calibration
    }
    else if (x > 220) {
      // High speed: >220 RPM = more pulses/ms = need faster response
      MEASUREMENT_INTERVAL = 300;
      minPulseGap = 5000;     // 5ms debounce (MORE sensitive)
      y = 22.575;             // Calibration for high speed
    }
    
    // ===== STEP 4: RPM CALCULATION =====
    // Convert pulse count to revolutions per second, then multiply by 60 for RPM
    float rps = (float)pulses / (MEASUREMENT_INTERVAL / 1000.0);
    // RPM = (pulses per second) * (calibration factor) / (magnets per revolution)
    // The calibration factor 'y' corrects for individual motor characteristics
    float rpm = (rps * y) / MAGNET_COUNT;
    
    // ===== STEP 5: ACCUMULATE FOR AVERAGING =====
    // Add current RPM to running sum (collected every 300ms)
    i++;               // Increment sample counter
    s = s + rpm;       // Add to accumulator
    
    // ===== STEP 6: SERIAL OUTPUT =====
    // Send averaged RPM value to serial monitor
    // x = moving average of previous 3 samples
    Serial.print("   RPM: ");
    Serial.println(x);

    // ===== TIMING UPDATE =====
    lastMeasureTimeReed = now;  // Update timestamp for next interval check
  }
}
