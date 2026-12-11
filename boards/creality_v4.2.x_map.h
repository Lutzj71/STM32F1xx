/*
  creality_v4.2.x_map.h - driver code for STM32F103RC ARM processors

  Part of grblHAL

  grblHAL is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  grblHAL is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with grblHAL. If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef STM32F103xE
#error "This board has a STM32F10RCT6 processor, select a corresponding build!"
#endif

#if N_ABC_MOTORS > 1
#error "Axis configuration is not supported!"
#endif

#ifdef BOARD_CREALITY_V4_2_7
#define BOARD_NAME "Creality v4.2.7"
#else
#define BOARD_NAME "Creality v4.2.2"
#endif

//#define I2C_PORT        1 ??
#define SERIAL_PORT     1 // GPIOA: TX = 9, RX = 10
#define SERIAL1_PORT    3 // GPIOB: TX = 10, RX = 11 - to Trinamic drivers

#ifdef BOARD_CREALITY_V4_2_7

// Define step pulse output pins.
#define X_STEP_PORT             GPIOB
#define X_STEP_PIN              9
#define Y_STEP_PORT             GPIOB
#define Y_STEP_PIN              7
#define Z_STEP_PORT             GPIOB
#define Z_STEP_PIN              5
#define STEP_OUTMODE            GPIO_BITBAND

// Define step direction output pins.
#define X_DIRECTION_PORT        GPIOC
#define X_DIRECTION_PIN         2
#define Y_DIRECTION_PORT        GPIOB
#define Y_DIRECTION_PIN         8
#define Z_DIRECTION_PORT        GPIOB
#define Z_DIRECTION_PIN         6
#define DIRECTION_OUTMODE       GPIO_BITBAND

#else

// Define step pulse output pins.
#define X_STEP_PORT             GPIOC
#define X_STEP_PIN              2
#define Y_STEP_PORT             GPIOB
#define Y_STEP_PIN              8
#define Z_STEP_PORT             GPIOB
#define Z_STEP_PIN              6
#define STEP_OUTMODE            GPIO_BITBAND

// Define step direction output pins.
#define X_DIRECTION_PORT        GPIOB
#define X_DIRECTION_PIN         9
#define Y_DIRECTION_PORT        GPIOB
#define Y_DIRECTION_PIN         7
#define Z_DIRECTION_PORT        GPIOB
#define Z_DIRECTION_PIN         5
#define DIRECTION_OUTMODE       GPIO_BITBAND

#endif

// Define stepper driver enable/disable output pin.
#define STEPPERS_ENABLE_PORT    GPIOC
#define STEPPERS_ENABLE_PIN     3

// Define homing/hard limit switch input pins.
#define LIMIT_PORT              GPIOA
#define X_LIMIT_PIN             5
#define Y_LIMIT_PIN             6
#define Z_LIMIT_PIN             7
#define LIMIT_INMODE            GPIO_BITBAND

// Define ganged axis or A axis step pulse and step direction output pins.
#if N_ABC_MOTORS == 1
#define M3_AVAILABLE
#ifdef BOARD_CREALITY_V4_2_7
#define M3_STEP_PORT            GPIOB
#define M3_STEP_PIN             3
#define M3_DIRECTION_PORT       GPIOB
#define M3_DIRECTION_PIN        4
#else
#define M3_STEP_PORT            GPIOB
#define M3_STEP_PIN             4
#define M3_DIRECTION_PORT       GPIOB
#define M3_DIRECTION_PIN        3
#endif
#endif

#ifdef CREALITY_LASER_CTRL
// Laser variant for the laser_ctrl board (docs/laser_ctrl.md): spindle PWM on the BLTouch
// connector pin 5 "OUT" = PB1 (TIM3_CH4, wired directly, buffered to 5 V on laser_ctrl; pin 3
// "IN" is PB0), spindle enable on the NOZ heater MOSFET (PA1), which drives the laser power
// relay coil. PC7 is SD card detect - not used as output. No probe (PB1 is taken).
#define AUXOUTPUT0_PORT         GPIOA // Spindle enable, NOZ heater MOSFET -> laser power relay
#define AUXOUTPUT0_PIN          1
#define AUXOUTPUT5_PORT         GPIOB // Spindle PWM, BLTouch connector pin 5 (OUT)
#define AUXOUTPUT5_PIN          1
// No spindle direction output (SPINDLE0_ENABLE=SPINDLE_PWM0_NODIR): PC6 is also aux input 0.
#if SDCARD_ENABLE
// On-board microSD slot on the SDIO bus (Src/diskio_sdio.c), used for firmware updates from the panel:
// D0-D3 = PC8-PC11, CK = PC12, CMD = PD2. 1-bit bus, only D0 is driven; D1-D3 are inputs with pull-up.
// Card detect (PC7) is not read: the card is mounted at startup or with $FM.
#define SDCARD_SDIO             1
#endif
#else
#define AUXOUTPUT0_PORT         GPIOA // Spindle PWM
#define AUXOUTPUT0_PIN          1
#define AUXOUTPUT1_PORT         GPIOC // Spindle direction
#define AUXOUTPUT1_PIN          6
#define AUXOUTPUT2_PORT         GPIOC // Spindle enable, FAN1
#define AUXOUTPUT2_PIN          7
#endif
#define AUXOUTPUT3_PORT         GPIOA // Coolant flood
#define AUXOUTPUT3_PIN          2
#define AUXOUTPUT4_PORT         GPIOA // Coolant mist
#define AUXOUTPUT4_PIN          0

// Define driver spindle pins
#if DRIVER_SPINDLE_ENABLE & SPINDLE_ENA
#ifdef CREALITY_LASER_CTRL
#define SPINDLE_ENABLE_PORT     AUXOUTPUT0_PORT
#define SPINDLE_ENABLE_PIN      AUXOUTPUT0_PIN
#else
#define SPINDLE_ENABLE_PORT     AUXOUTPUT2_PORT
#define SPINDLE_ENABLE_PIN      AUXOUTPUT2_PIN
#endif
#endif
#if DRIVER_SPINDLE_ENABLE & SPINDLE_PWM
#ifdef CREALITY_LASER_CTRL
#define SPINDLE_PWM_PORT_BASE   GPIOB_BASE
#define SPINDLE_PWM_PORT        AUXOUTPUT5_PORT
#define SPINDLE_PWM_PIN         AUXOUTPUT5_PIN
#else
#define SPINDLE_PWM_PORT_BASE   GPIOA_BASE
#define SPINDLE_PWM_PORT        AUXOUTPUT0_PORT
#define SPINDLE_PWM_PIN         AUXOUTPUT0_PIN
#endif
#endif
#if DRIVER_SPINDLE_ENABLE & SPINDLE_DIR
#define SPINDLE_DIRECTION_PORT  AUXOUTPUT1_PORT
#define SPINDLE_DIRECTION_PIN   AUXOUTPUT1_PIN
#endif

// Define flood and mist coolant enable output pins.
#if COOLANT_ENABLE & COOLANT_FLOOD
#define COOLANT_FLOOD_PORT      AUXOUTPUT3_PORT
#define COOLANT_FLOOD_PIN       AUXOUTPUT3_PIN
#endif
#if COOLANT_ENABLE & COOLANT_MIST
#define COOLANT_MIST_PORT       AUXOUTPUT4_PORT
#define COOLANT_MIST_PIN        AUXOUTPUT4_PIN
#endif

#define AUXINPUT0_PORT          GPIOC // Safety door
#define AUXINPUT0_PIN           6
#define AUXINPUT1_PORT          GPIOB
#define AUXINPUT1_PIN           2
#ifndef CREALITY_LASER_CTRL // PB1 is the laser PWM output there
#define AUXINPUT2_PORT          GPIOB // Probe
#define AUXINPUT2_PIN           1
#endif
#define AUXINPUT3_PORT          GPIOB // Reset/EStop
#define AUXINPUT3_PIN           15
#define AUXINPUT4_PORT          GPIOB // Feed hold
#define AUXINPUT4_PIN           13
#define AUXINPUT5_PORT          GPIOB // Cycle start
#define AUXINPUT5_PIN           12

// Define user-control controls (cycle start, reset, feed hold) input pins.
#if CONTROL_ENABLE & CONTROL_HALT
#define RESET_PORT              AUXINPUT3_PORT
#define RESET_PIN               AUXINPUT3_PIN
#endif
#if CONTROL_ENABLE & CONTROL_FEED_HOLD
#define FEED_HOLD_PORT          AUXINPUT4_PORT
#define FEED_HOLD_PIN           AUXINPUT4_PIN
#endif
#if CONTROL_ENABLE & CONTROL_CYCLE_START
#define CYCLE_START_PORT        AUXINPUT5_PORT
#define CYCLE_START_PIN         AUXINPUT5_PIN
#endif

#if PROBE_ENABLE
#define PROBE_PORT              AUXINPUT2_PORT
#define PROBE_PIN               AUXINPUT2_PIN
#endif

#if I2C_STROBE_ENABLE
#define I2C_STROBE_PORT         AUXINPUT1_PORT
#define I2C_STROBE_PIN          AUXINPUT1_PIN
#endif

#if SAFETY_DOOR_ENABLE
#define SAFETY_DOOR_PORT        AUXINPUT0_PORT
#define SAFETY_DOOR_PIN         AUXINPUT0_PIN
#elif MOTOR_FAULT_ENABLE
#define MOTOR_FAULT_PORT        AUXINPUT0_PORT
#define MOTOR_FAULT_PIN         AUXINPUT0_PIN
#endif
