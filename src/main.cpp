// Teensy 4.1 — Two 5kHz square waves, PWM2 shifted + PHASE_SHIFT_NS ns
// Pin 4  → FlexPWM2_0_A
// Pin 33 → FlexPWM2_0_B  (same submodule, so perfect sync + phase control)

#include <Arduino.h>

// --- Configuration ---
const float PHASE_SHIFT_NS   = 107.0f;    // x ns shift for PWM2
const float TEENSY_BUS_MHZ   = 150.0f;    // FlexPWM clock (IPG = 150 MHz)
const float TARGET_FREQ_HZ   = 5000.0f;   // 5 kHz

// Derived constants
const uint16_t MODULO      = (uint16_t)(TEENSY_BUS_MHZ * 1e6 / TARGET_FREQ_HZ) - 1; // 29999
const uint16_t HALF_MODULO = (MODULO + 1) / 2;                                       // 50% duty
const uint16_t PHASE_TICKS = (uint16_t)(PHASE_SHIFT_NS * TEENSY_BUS_MHZ / 1000.0f); // 37 ticks ≈ 247 ns

void setup() {
  // --- Stop FlexPWM2 submodule 0 for safe config ---
  FLEXPWM2_MCTRL |= FLEXPWM_MCTRL_CLDOK(1 << 0);   // clear load-ok flags
  FLEXPWM2_MCTRL &= ~FLEXPWM_MCTRL_RUN(1 << 0);     // stop submodule 0

  // --- Submodule 0 control registers ---
  FLEXPWM2_SM0CTRL2 = FLEXPWM_SMCTRL2_INDEP;        // A and B independent
  FLEXPWM2_SM0CTRL  = FLEXPWM_SMCTRL_FULL | FLEXPWM_SMCTRL_PRSC(0); // full-cycle reload, prescaler /1

  // --- Timing ---
  FLEXPWM2_SM0INIT  = 0;                             // counter starts at 0
  FLEXPWM2_SM0VAL1  = MODULO;                        // period

  // PWM1 (Pin 4 = PWM2_0_A): symmetric 50%, no phase offset
  FLEXPWM2_SM0VAL0  = 0;
  FLEXPWM2_SM0VAL2  = 0;                             // PWMA goes high at 0
  FLEXPWM2_SM0VAL3  = HALF_MODULO;                   // PWMA goes low at half period

  // PWM2 (Pin 33 = PWM2_0_B): same duty, shifted by PHASE_TICKS
  FLEXPWM2_SM0VAL4  = PHASE_TICKS;                   // PWMB goes high after shift
  FLEXPWM2_SM0VAL5  = HALF_MODULO + PHASE_TICKS;    // PWMB goes low after shift + half

  // --- Enable outputs ---
  FLEXPWM2_SM0OCTRL = 0;                             // active-high outputs
  FLEXPWM2_OUTEN   |= FLEXPWM_OUTEN_PWMA_EN(1 << 0) | FLEXPWM_OUTEN_PWMB_EN(1 << 0);

  // --- Load and run ---
  FLEXPWM2_MCTRL   |= FLEXPWM_MCTRL_LDOK(1 << 0);  // load new values
  FLEXPWM2_MCTRL   |= FLEXPWM_MCTRL_RUN(1 << 0);    // start

  // Configure the actual output pins to be driven by FlexPWM
  // Pin 4  → FLEXPWM2_0_A  (IOMUXC: ALT1)
  IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_06 = 1;
  IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_06 = IOMUXC_PAD_DSE(7);

  // Pin 33 → FLEXPWM2_0_B  (IOMUXC: ALT1)
  IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_07 = 1;
  IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_07 = IOMUXC_PAD_DSE(7);

  Serial.begin(115200);
  Serial.printf("MODULO=%u  HALF=%u  PHASE_TICKS=%u (%.1f ns)\n",
                MODULO, HALF_MODULO, PHASE_TICKS,
                PHASE_TICKS / TEENSY_BUS_MHZ * 1000.0f);
}

void loop() {
  // Nothing needed — PWM runs in hardware
}