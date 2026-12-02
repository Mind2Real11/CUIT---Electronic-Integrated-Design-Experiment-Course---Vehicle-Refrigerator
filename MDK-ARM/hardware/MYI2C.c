#include "MYI2C.h"
#include "i2c.h"
#include <string.h>

#define MYI2C_TIMEOUT_MS 25U

MYI2C_Struct SENx;

void MYI2C_Init(MYI2C_Struct *pst, unsigned int ReadTimMS, unsigned char xAddr)
{
    if (pst == NULL) return;
    memset(pst, 0, sizeof(*pst));
    pst->Adrr = xAddr;
    pst->SetRTim = ReadTimMS > MinReadTim ? ReadTimMS : MinReadTim;
    pst->Step = SENSOR_IDLE;
    pst->ErrFlag = 1U; /* No valid result yet. */
}

unsigned char MYI2C_READ_FUNC(MYI2C_Struct *pst, unsigned char device_addr,
                               unsigned char register_addr, unsigned char *pDat, unsigned char len)
{
    HAL_StatusTypeDef status;
    if (pst == NULL) return 1U;
    if (pDat == NULL || len == 0U || len >= MYI2C_Buffer_Size || device_addr > 0x7fU) {
        pst->ErrFlag = 1U;
        return 1U;
    }
    if (register_addr != 0U) {
        status = HAL_I2C_Mem_Read(&hi2c1, (uint16_t)device_addr << 1, register_addr,
                                  I2C_MEMADD_SIZE_8BIT, pDat, len, MYI2C_TIMEOUT_MS);
    } else {
        status = HAL_I2C_Master_Receive(&hi2c1, (uint16_t)device_addr << 1,
                                        pDat, len, MYI2C_TIMEOUT_MS);
    }
    pst->ErrFlag = status == HAL_OK ? 0U : 1U;
    return pst->ErrFlag;
}

unsigned char MYI2C_WRITE_FUNC(MYI2C_Struct *pst, unsigned char device_addr,
                                unsigned char register_addr, unsigned char *pDat, unsigned char len)
{
    uint8_t data[MYI2C_Buffer_Size + 1U];
    HAL_StatusTypeDef status;
    if (pst == NULL) return 1U;
    if ((len != 0U && pDat == NULL) || len >= MYI2C_Buffer_Size || device_addr > 0x7fU) {
        pst->ErrFlag = 1U;
        return 1U;
    }
    data[0] = register_addr;
    if (len != 0U) memcpy(&data[1], pDat, len);
    status = HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)device_addr << 1,
                                     data, (uint16_t)len + 1U, MYI2C_TIMEOUT_MS);
    pst->ErrFlag = status == HAL_OK ? 0U : 1U;
    return pst->ErrFlag;
}

unsigned char CheckCrc8(unsigned char *pDat, unsigned char Lenth)
{
    unsigned char crc = 0xffU, i, j;
    for (i = 0; i < Lenth; ++i) {
        crc ^= pDat[i];
        for (j = 0; j < 8U; ++j)
            crc = (crc & 0x80U) ? (unsigned char)((crc << 1) ^ 0x31U) : (unsigned char)(crc << 1);
    }
    return crc;
}

__weak void MYI2C_MeasurementComplete(const MYI2C_Struct *pst)
{
    (void)pst;
}

/* Call every MYI2C_Tick ms from the main loop, never from an ISR. */
void MYI2C_Handle(MYI2C_Struct *pst)
{
    uint32_t raw;
    if (pst == NULL) return;
    const uint8_t u8PreviousStep = pst->Step;
    pst->timcnt += MYI2C_Tick;
    if (pst->timcnt > PowerOnTim && pst->Step == SENSOR_IDLE) {
        pst->SendByte[0] = 0x33U;
        pst->SendByte[1] = 0x00U;
        if (MYI2C_WRITE_FUNC(pst, pst->Adrr, 0xACU, pst->SendByte, 2U) == 0U) {
            pst->Step = SENSOR_MEASURE;
            /* A successful command is not yet a valid measurement. */
            pst->ErrFlag = 1U;
        } else {
            pst->Step = SENSOR_COMPLETE;
        }
    } else if (pst->timcnt > MeasureTim && pst->Step == SENSOR_MEASURE) {
        pst->Step = SENSOR_COMPLETE;
        if (MYI2C_READ_FUNC(pst, pst->Adrr, 0U, pst->ReadByte, 7U) == 0U) {
            if (CheckCrc8(pst->ReadByte, 6U) == pst->ReadByte[6] &&
                (pst->ReadByte[0] & 0x98U) == 0x18U) {
                raw = ((uint32_t)pst->ReadByte[1] << 12) | ((uint32_t)pst->ReadByte[2] << 4) | (pst->ReadByte[3] >> 4);
                pst->RH = (float)raw * 100.0f / 1048576.0f;
                raw = ((uint32_t)(pst->ReadByte[3] & 0x0fU) << 16) | ((uint32_t)pst->ReadByte[4] << 8) | pst->ReadByte[5];
                pst->T = (float)raw * 200.0f / 1048576.0f - 50.0f;
            } else {
                pst->ErrFlag = 2U;
            }
        }
    } else if (pst->timcnt > pst->SetRTim) {
        pst->Step = SENSOR_IDLE;
        pst->timcnt = 0U;
    }

    if (pst->Step == SENSOR_COMPLETE && u8PreviousStep != SENSOR_COMPLETE) {
        MYI2C_MeasurementComplete(pst);
    }
}
