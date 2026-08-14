#ifndef APP_H
#define APP_H

#include "main.h"
#include <stdint.h>

#define CAN_ID_STATUS       0x100
#define CAN_ID_COMMAND      0x200
#define CAN_ID_FAULT        0x300
#define CAN_ID_DIAGNOSTIC   0x301

#define FAULT_LOW_VOLTAGE   0x00000001
#define FAULT_HIGH_VOLTAGE  0x00000002
#define FAULT_HIGH_CURRENT  0x00000004
#define FAULT_HIGH_TEMP     0x00000008
#define FAULT_CAN           0x00000010

typedef enum
{
    VEHICLE_OFF = 0,
    VEHICLE_IDLE = 1,
    VEHICLE_RUN = 2,
    VEHICLE_FAULT = 3
} VehicleMode;

typedef struct
{
    uint16_t rpm;
    uint16_t speed;
    uint8_t throttle;
    uint16_t battery_voltage;
    int16_t battery_current;
    int16_t temperature;
    uint8_t inputs;
    uint8_t outputs;
    uint32_t faults;
    uint32_t warnings;
    VehicleMode mode;
    uint32_t uptime;
    uint32_t can_rx;
    uint32_t can_tx;
} VehicleState;

extern VehicleState vehicle;

void App_Init(void);
void App_Task(void);
void App_10ms(void);
void App_100ms(void);
void App_1s(void);

void App_CAN_Rx(uint32_t id, uint8_t *data, uint8_t length);

void App_SetOutput(uint8_t channel, uint8_t value);
void App_AllOutputsOff(void);

uint32_t App_GetFaults(void);

#endif