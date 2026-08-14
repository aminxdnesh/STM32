#include "app.h"
#include <string.h>

VehicleState vehicle;

static uint16_t adc_data[4];
static uint32_t last_10ms;
static uint32_t last_100ms;
static uint32_t last_1s;

static uint16_t battery_voltage;
static int16_t battery_current;
static int16_t temperature;
static uint8_t throttle;
static uint8_t output_state;

extern ADC_HandleTypeDef hadc1;
extern IWDG_HandleTypeDef hiwdg;

static void read_sensors(void)
{
    uint32_t v;
    uint32_t c;
    uint32_t t;
    uint32_t th;

    v = adc_data[0];
    c = adc_data[1];
    t = adc_data[2];
    th = adc_data[3];

    battery_voltage = (uint16_t)((v * 3300UL * 11UL) / (4095UL * 10UL));

    battery_current = (int16_t)((c * 3300UL) / 4095UL);

    temperature = (int16_t)((t * 3300UL) / 4095UL);

    throttle = (uint8_t)((th * 100UL) / 4095UL);

    vehicle.inputs = 0;

    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_0) == GPIO_PIN_SET)
        vehicle.inputs |= 0x01;

    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_1) == GPIO_PIN_SET)
        vehicle.inputs |= 0x02;

    vehicle.battery_voltage = battery_voltage;
    vehicle.battery_current = battery_current;
    vehicle.temperature = temperature;
    vehicle.throttle = throttle;
}

static void check_faults(void)
{
    vehicle.faults = 0;

    if (battery_voltage < 900)
        vehicle.faults |= FAULT_LOW_VOLTAGE;

    if (battery_voltage > 1600)
        vehicle.faults |= FAULT_HIGH_VOLTAGE;

    if (battery_current > 3000)
        vehicle.faults |= FAULT_HIGH_CURRENT;

    if (temperature > 3000)
        vehicle.faults |= FAULT_HIGH_TEMP;

    if (vehicle.faults != 0)
    {
        vehicle.mode = VEHICLE_FAULT;
        App_AllOutputsOff();
    }
    else if (throttle > 0)
    {
        vehicle.mode = VEHICLE_RUN;
    }
    else
    {
        vehicle.mode = VEHICLE_IDLE;
    }
}

static void update_state(void)
{
    vehicle.outputs = output_state;
    vehicle.uptime = HAL_GetTick();
}

void App_Init(void)
{
    memset(&vehicle, 0, sizeof(vehicle));

    vehicle.mode = VEHICLE_OFF;

    output_state = 0;

    HAL_GPIO_WritePin(
        GPIOD,
        GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3,
        GPIO_PIN_RESET
    );

    HAL_ADC_Start_DMA(
        &hadc1,
        (uint32_t *)adc_data,
        4
    );

    last_10ms = HAL_GetTick();
    last_100ms = HAL_GetTick();
    last_1s = HAL_GetTick();

    HAL_IWDG_Refresh(&hiwdg);
}

void App_Task(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - last_10ms) >= 10)
    {
        last_10ms = now;
        App_10ms();
    }

    if ((now - last_100ms) >= 100)
    {
        last_100ms = now;
        App_100ms();
    }

    if ((now - last_1s) >= 1000)
    {
        last_1s = now;
        App_1s();
    }

    HAL_IWDG_Refresh(&hiwdg);
}

void App_10ms(void)
{
    read_sensors();
    check_faults();
    update_state();
}

void App_100ms(void)
{
    CAN_SendStatus();
}

void App_1s(void)
{
    vehicle.uptime = HAL_GetTick();
}

void App_SetOutput(uint8_t channel, uint8_t value)
{
    GPIO_PinState state;

    if (vehicle.faults != 0)
        return;

    state = value ? GPIO_PIN_SET : GPIO_PIN_RESET;

    switch (channel)
    {
        case 0:
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, state);
            break;

        case 1:
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_1, state);
            break;

        case 2:
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, state);
            break;

        case 3:
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_3, state);
            break;

        default:
            return;
    }

    if (value)
        output_state |= (1 << channel);
    else
        output_state &= ~(1 << channel);

    vehicle.outputs = output_state;
}

void App_AllOutputsOff(void)
{
    HAL_GPIO_WritePin(
        GPIOD,
        GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3,
        GPIO_PIN_RESET
    );

    output_state = 0;
    vehicle.outputs = 0;
}

uint32_t App_GetFaults(void)
{
    return vehicle.faults;
}

void App_CAN_Rx(uint32_t id, uint8_t *data, uint8_t length)
{
    vehicle.can_rx++;

    if (id == CAN_ID_COMMAND && length >= 3)
    {
        switch (data[0])
        {
            case 1:
                App_SetOutput(data[1], data[2]);
                break;

            case 2:
                App_AllOutputsOff();
                break;

            case 3:
                if (vehicle.faults == 0)
                    vehicle.mode = VEHICLE_IDLE;
                break;

            default:
                break;
        }
    }

    if (id == CAN_ID_DIAGNOSTIC && length >= 1)
    {
        if (data[0] == 0x01)
            CAN_SendFaults();

        if (data[0] == 0x02)
            CAN_SendStatus();
    }
}