#include "app.h"

extern CAN_HandleTypeDef hcan1;

static uint32_t last_status_send;

void CAN_Init_App(void)
{
    CAN_FilterTypeDef filter;

    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0;
    filter.FilterIdLow = 0;
    filter.FilterMaskIdHigh = 0;
    filter.FilterMaskIdLow = 0;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14;

    HAL_CAN_ConfigFilter(&hcan1, &filter);

    HAL_CAN_Start(&hcan1);

    HAL_CAN_ActivateNotification(
        &hcan1,
        CAN_IT_RX_FIFO0_MSG_PENDING
    );

    last_status_send = HAL_GetTick();
}

void CAN_SendStatus(void)
{
    CAN_TxHeaderTypeDef header;
    uint8_t data[8];
    uint32_t mailbox;

    header.StdId = CAN_ID_STATUS;
    header.ExtId = 0;
    header.IDE = CAN_ID_STD;
    header.RTR = CAN_RTR_DATA;
    header.DLC = 8;
    header.TransmitGlobalTime = DISABLE;

    data[0] = vehicle.rpm >> 8;
    data[1] = vehicle.rpm;

    data[2] = vehicle.speed >> 8;
    data[3] = vehicle.speed;

    data[4] = vehicle.throttle;
    data[5] = vehicle.mode;

    data[6] = vehicle.faults & 0xFF;
    data[7] = vehicle.outputs;

    if (HAL_CAN_AddTxMessage(
            &hcan1,
            &header,
            data,
            &mailbox) == HAL_OK)
    {
        vehicle.can_tx++;
    }
}

void CAN_SendFaults(void)
{
    CAN_TxHeaderTypeDef header;
    uint8_t data[8];
    uint32_t mailbox;
    uint32_t faults;

    faults = vehicle.faults;

    header.StdId = CAN_ID_FAULT;
    header.ExtId = 0;
    header.IDE = CAN_ID_STD;
    header.RTR = CAN_RTR_DATA;
    header.DLC = 8;
    header.TransmitGlobalTime = DISABLE;

    data[0] = faults >> 24;
    data[1] = faults >> 16;
    data[2] = faults >> 8;
    data[3] = faults;

    data[4] = vehicle.battery_voltage >> 8;
    data[5] = vehicle.battery_voltage;

    data[6] = vehicle.temperature >> 8;
    data[7] = vehicle.temperature;

    if (HAL_CAN_AddTxMessage(
            &hcan1,
            &header,
            data,
            &mailbox) == HAL_OK)
    {
        vehicle.can_tx++;
    }
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef header;
    uint8_t data[8];

    if (hcan->Instance != CAN1)
        return;

    if (HAL_CAN_GetRxMessage(
            hcan,
            CAN_RX_FIFO0,
            &header,
            data) != HAL_OK)
    {
        vehicle.faults |= FAULT_CAN;
        return;
    }

    if (header.IDE == CAN_ID_STD)
        App_CAN_Rx(header.StdId, data, header.DLC);
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan->Instance == CAN1)
        vehicle.faults |= FAULT_CAN;
}