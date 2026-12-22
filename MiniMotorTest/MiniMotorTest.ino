#include "sinusoids.h"

#define DEBUG_SLOWDOWN 10U 

#define POSITIVE_PHASE 1
#define NEGATIVE_PHASE 0
#define OUTPUT 1
#define INPUT 0
#define HIGH 1
#define LOW 0

#define PHASE_A_PINS PIND
#define PHASE_B_PINS PINB
#define SETUP_PHASE_A_PINS DDRD
#define SETUP_PHASE_B_PINS DDRB

#define GPIO_NUM_1 1
#define GPIO_NUM_2 2
#define GPIO_NUM_3 3
#define GPIO_NUM_4 4
#define GPIO_NUM_5 5
#define GPIO_NUM_6 6
#define GPIO_NUM_7 7
#define GPIO_NUM_8 8
#define GPIO_NUM_9 9
#define GPIO_NUM_10 10

#define PIND1 1U
#define PIND2 2U
#define PIND3 3U
#define PIND4 4U
#define PIND5 5U
#define PIND6 6U
#define PIND7 7U
#define PINB0 0U
#define PINB1 1U
#define PINB2 2U
#define PINB3 3U
#define PINB4 4U

#define PIN1 PIND1
#define PIN2 PIND2
#define PIN3 PIND3
#define PIN4 PIND4
#define PIN5 PIND5
#define PIN6 PIND6
#define PIN7 PIND7
#define PIN8 PINB0
#define PIN9 PINB1
#define PIN10 PINB2
#define PIN11 PINB3
#define PIN12 PINB4

#define PHASE_A_SIDE_1 PIN3
#define PHASE_A_SIDE_2 PIN5
#define PHASE_B_SIDE_1 PIN9
#define PHASE_B_SIDE_2 PIN10

// Set base parameters for motor controller
const uint16_t MOTOR_REVOLUTION_RATE = 1; // Hertz, rate at which the output shaft should complete a full revolution
const uint16_t GEARBOX_RATIO = 20;   // TODO Find the real ratio // microseconds, Ratio of gearbox (output shaft revolutions per motor revolution)
const uint16_t NUM_POLE_PAIRS = 5; // Number of coil pairs in the motor
const uint16_t MOTOR_STEP_COUNT = 0; // Hertz
const uint16_t MOTOR_STEP_DELAY = 0; // microseconds
const uint16_t MICROSTEP_CHOPPING_FREQUENCY = 50000; // Hertz
const uint16_t MICROSTEP_DELAY = 0; // microseconds
const uint16_t MICROSTEP_COUNT = 0; // Number of microsteps into the current step

// Calculate derived parameters for motor controller
const uint32_t MOTOR_REVOLUTION_PERIOD = 1000000 / MOTOR_REVOLUTION_RATE; // microseconds /// 1000000
const uint32_t MOTOR_CYCLE_RATE = MOTOR_REVOLUTION_RATE * GEARBOX_RATIO; // Hertz /// 20
const uint32_t MOTOR_CYCLE_PERIOD = 1000000 / GEARBOX_RATIO; // microseconds /// 50000
const uint32_t NUM_MOTOR_CYCLES_PER_REVOLUTION = GEARBOX_RATIO; // 20
const uint32_t NUM_STEPS_PER_MOTOR_CYCLE = 360 / (NUM_POLE_PAIRS * 4); // microseconds /// 18
const uint32_t NUM_STEPS_PER_SHAFT_REVOLUTION = NUM_STEPS_PER_MOTOR_CYCLE * GEARBOX_RATIO; // Hertz /// 360
const uint32_t MOTOR_STEP_RATE = MOTOR_CYCLE_RATE * NUM_STEPS_PER_MOTOR_CYCLE; // Hertz /// 360
const uint32_t MOTOR_STEP_PERIOD = MOTOR_CYCLE_PERIOD / NUM_STEPS_PER_MOTOR_CYCLE; // microseconds /// 2778
const uint32_t MICROSTEP_CHOPPING_PERIOD = 1000000 / MICROSTEP_CHOPPING_FREQUENCY; // Number of microsteps per step of the motor /// 20
const uint32_t NUM_MICROSTEPS_PER_STEP = MOTOR_STEP_PERIOD / MICROSTEP_CHOPPING_PERIOD; // Number of microsteps per period of the motor cycle /// 139
const uint32_t NUM_STEPS_COUNT = 0; // Number of steps into the current motor cycle
const uint32_t MICROSTEPS_PER_MOTOR_CYCLE = MOTOR_CYCLE_PERIOD / MICROSTEP_CHOPPING_PERIOD; // Number of microsteps per revolution of the motor /// 2500
const uint32_t NUM_MICROSTEPS_PER_REVOLUTION = MOTOR_REVOLUTION_PERIOD / MICROSTEP_CHOPPING_PERIOD; // Current microstep number in this cycle /// 50000

// const uint32_t PHASE_INDUCTANCE; // nanoHenries
// const uint32_t PHASE_RESISTANCE; // Ohms
// const uint32_t AVG_MOTOR_VOLTAGE; // milliVolts
// const uint32_t AVG_MOTOR_CURRENT; // milliAmps
// const uint32_t INSTANTANEOUS_MOTOR_VOLTAGE; // milliVolts
// const uint32_t INSTANTANEOUS_MOTOR_CURRENT; // milliAmps

uint16_t first_microstep_delays[NUM_MICROSTEPS_PER_STEP];
uint16_t next_microstep_delays[NUM_MICROSTEPS_PER_STEP];
uint16_t last_microstep_delays[NUM_MICROSTEPS_PER_STEP];

uint32_t saved_time = 0; // microseconds
uint32_t new_time = 0; // microseconds
int8_t phase_a_polarity = 0; // 1 for positive phase, 0 for negative phase (positive phase defined as voltage of phase A side 1 > phase A side 2)
int8_t phase_b_polarity = 0; // 1 for positive phase, 0 for negative phase (positive phase defined as voltage of phase B side 1 > phase B side 2)

void setup() {
  // Set up GPIO pins for 2-phase motor controller
  SETUP_PHASE_A_PINS |= ((OUTPUT << PHASE_A_SIDE_1) | (OUTPUT << PHASE_A_SIDE_2));
  SETUP_PHASE_B_PINS |= ((OUTPUT << PHASE_B_SIDE_1) | (OUTPUT << PHASE_B_SIDE_2));

  Serial.begin(115200);

  // Serial.println(NUM_MOTOR_CYCLES_PER_REVOLUTION);
  // Serial.println(NUM_STEPS_PER_MOTOR_CYCLE);
  // Serial.println(NUM_MICROSTEPS_PER_STEP);
  // Serial.println(MICROSTEP_CHOPPING_PERIOD);
  // Serial.println(NUM_MOTOR_CYCLES_PER_REVOLUTION * NUM_STEPS_PER_MOTOR_CYCLE * NUM_MICROSTEPS_PER_STEP * MICROSTEP_CHOPPING_PERIOD / 1000000);

  for(int k = 0; k < NUM_MICROSTEPS_PER_STEP; k += 1){
    first_microstep_delays[k] = DEBUG_SLOWDOWN * (uint16_t)(abs(MICROSTEP_DURATIONS_B[k]) > abs(MICROSTEP_DURATIONS_A[k]) ? abs(MICROSTEP_DURATIONS_A[k]) : abs(MICROSTEP_DURATIONS_B[k]));
    next_microstep_delays[k] = DEBUG_SLOWDOWN * (uint16_t)(abs(abs(MICROSTEP_DURATIONS_B[k]) - abs(MICROSTEP_DURATIONS_A[k])));
    last_microstep_delays[k] = (uint16_t)((DEBUG_SLOWDOWN * MICROSTEP_CHOPPING_PERIOD)- (first_microstep_delays[k] + next_microstep_delays[k]));
  }
}

void loop() {
  // Serial.println("Loop START");

  // Each "loop()" execution should rotate the drive shaft 360 degrees

  // NOTE: The commented "for" loops are not necessary for proper code function, but help explain what is happening at a physical level. They also slow down code
  // execution dramatically and are commented for that reason

  // Complete a full shaft revolution, indexing with 'i'
  //for(int i = 0; i < NUM_MOTOR_CYCLES_PER_REVOLUTION; i += 1){ 
    // Complete a full motor revolution, indexing with 'j' over the steps in a motor cycle
    //for (int j = 0; j < NUM_STEPS_PER_MOTOR_CYCLE; j += 1){
      // Complete a step, indexing with 'k' over the microsteps in a step
      for (int k = 0; k < NUM_MICROSTEPS_PER_STEP; k += 1) {
        phase_a_polarity = (MICROSTEP_DURATIONS_A[k] > 0) ? POSITIVE_PHASE : NEGATIVE_PHASE;
        phase_b_polarity = (MICROSTEP_DURATIONS_B[k] > 0) ? POSITIVE_PHASE : NEGATIVE_PHASE;

        // Complete a microstep
        if (MICROSTEP_DURATIONS_A[k] != 0){
          PHASE_A_PINS = (phase_a_polarity << PHASE_A_SIDE_1) | (!phase_a_polarity << PHASE_A_SIDE_2);

        } else {
          PHASE_A_PINS = (LOW << PHASE_A_SIDE_1) | (LOW << PHASE_A_SIDE_2);

        }
        if (MICROSTEP_DURATIONS_B[k] != 0){
          PHASE_B_PINS = (phase_b_polarity << PHASE_B_SIDE_1) | (!phase_b_polarity << PHASE_B_SIDE_2);

        } else {
          PHASE_B_PINS = (LOW << PHASE_B_SIDE_1) | (LOW << PHASE_B_SIDE_2);

        }

        saved_time = millis();
        do {
          new_time = millis();
        } while((new_time - saved_time) <= first_microstep_delays[k]);

        if (abs(MICROSTEP_DURATIONS_B[k]) > abs(MICROSTEP_DURATIONS_A[k])){
          PHASE_A_PINS = (!phase_a_polarity << PHASE_A_SIDE_1) | (phase_a_polarity << PHASE_A_SIDE_2);
          saved_time = millis();
          do {
            new_time = millis();
          } while((new_time - saved_time) <= next_microstep_delays[k]);
          PHASE_B_PINS = (!phase_b_polarity << PHASE_B_SIDE_1) | (phase_b_polarity << PHASE_B_SIDE_2);

        } else if (abs(MICROSTEP_DURATIONS_B[k]) < abs(MICROSTEP_DURATIONS_A[k])){
          PHASE_B_PINS = (!phase_b_polarity << PHASE_B_SIDE_1) | (phase_b_polarity << PHASE_B_SIDE_2);
          saved_time = millis();
          do {
            new_time = millis();
          } while((new_time - saved_time) <= next_microstep_delays[k]);
          PHASE_A_PINS = (!phase_a_polarity << PHASE_A_SIDE_1) | (phase_a_polarity << PHASE_A_SIDE_2);

        } else {
          PHASE_A_PINS = (!phase_a_polarity << PHASE_A_SIDE_1) | (phase_a_polarity << PHASE_A_SIDE_2);
          PHASE_B_PINS = (!phase_b_polarity << PHASE_B_SIDE_1) | (phase_b_polarity << PHASE_B_SIDE_2);

        }
        saved_time = millis();
        do {
          new_time = millis();
        } while((new_time - saved_time) <= last_microstep_delays[k]);
      }
    //}
  //}

}
