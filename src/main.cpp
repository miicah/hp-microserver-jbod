/**
* JBOD PSU Controller
*/
#include "Arduino.h"

// Onboard LED
#define TX_LED 17
#define RX_LED 30

// Pins to switches/LED
// GREEN+ORANGE LED: HIGH = ON
#define POWER_SWITCH 5
#define ORANGE_POWER_LED 7
#define GREEN_POWER_LED 9

// Temp/fan control
#define TEMP_SENSOR A0
#define PWM_CONTROL 10
#define PWM_SENSE 16

// PSU Control/state
#define PSU_ON 2
#define PSU_ON_STATE LOW
#define PSU_OFF_STATE HIGH

// Unused
// #define PWR_OK 3
// #define RED_2 6
// #define WHITE 8

// CPU freq
#define F_CLK ((long)16000000)
// Standard fan PWM frequency is 25kHz
#define PWM_FREQ ((long)25000)
// e.g. PWM range is reversed on my TFC1212DE
#define REVERSE_PWM 1

int greenLedState = LOW;
int orangeLedState = HIGH;
int buttonState;
int lastButtonState = LOW;
bool powerSupplyOn = false;

unsigned long lastDebounceTime = 0; // the last time the output pin was toggled
unsigned long debounceDelay = 50; // the debounce time; increase if the output flickers
unsigned long pressDuration = 0; // how long the button has been held for
const int holdOff = 3000; // how long to hold the power switch to turn off the PSU

void psuOn(bool on)
{
  if (on) {
    powerSupplyOn = true;
    digitalWrite(PSU_ON, PSU_ON_STATE);
  } else {
    powerSupplyOn = false;
    digitalWrite(PSU_ON, PSU_OFF_STATE);
  }
}

void switchLed()
{
  orangeLedState = !orangeLedState;
  greenLedState = !greenLedState;
  digitalWrite(ORANGE_POWER_LED, orangeLedState);
  digitalWrite(GREEN_POWER_LED, greenLedState);
}

word percent_to_ocr1(word percentage) {
  if (REVERSE_PWM) {
    percentage = 100 - percentage;
  }
  return (ICR1 * percentage) / 100;
}

void timerSetup()
{
  pinMode(PWM_CONTROL, OUTPUT);

  // Enable the PWM output OC1B pin 10
  TCCR1A = _BV(COM1B1);

  // Set phase and frequency correct PWM and prescaler of 1 on timer 1
  TCCR1B = _BV(WGM13) | _BV(CS10);

  // Set TOP value for phase and phase correct PWM on timer 1 (phase correct counts up & down -> acts like 2x prescale)
  ICR1 = (F_CLK - PWM_FREQ) / (2 * PWM_FREQ);

  OCR1B = percent_to_ocr1(20); // pin 10
}

void setup()
{
  // Turn off extra board LEDs
  pinMode(TX_LED, OUTPUT);
  pinMode(RX_LED, OUTPUT);
  digitalWrite(RX_LED, HIGH);
  digitalWrite(TX_LED, HIGH);

  // Switch
  pinMode(POWER_SWITCH, INPUT_PULLUP);

  // LEDs
  pinMode(ORANGE_POWER_LED, OUTPUT);
  pinMode(GREEN_POWER_LED, OUTPUT);
  // pinMode(RED_2, OUTPUT);
  // pinMode(WHITE, OUTPUT);

  pinMode(PSU_ON, OUTPUT);
  psuOn(false);
  // pinMode(PWR_OK, INPUT);

  // Put the LEDs in a default state
  digitalWrite(ORANGE_POWER_LED, orangeLedState);
  digitalWrite(GREEN_POWER_LED, greenLedState);

  timerSetup();
}

void loop()
{
  int powerSwitch = digitalRead(POWER_SWITCH);

  if (powerSwitch != lastButtonState) {
    lastDebounceTime = millis(); // reset debounce timer
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (powerSwitch != buttonState) {
      buttonState = powerSwitch;

      if ((buttonState == LOW) && !powerSupplyOn) {
        switchLed();
        psuOn(true);
      }
    } else { // Button is being held down
      if ((millis() - lastDebounceTime) >= holdOff) {
        if ((buttonState == LOW) && powerSupplyOn) {
          switchLed();
          psuOn(false);
        }
      }
    }
  }

  lastButtonState = powerSwitch;
}