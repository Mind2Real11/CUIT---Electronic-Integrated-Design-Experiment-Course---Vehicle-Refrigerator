#ifndef _MYI2C_h_
#define _MYI2C_h_

/* AHT20 sample interface, using CubeMX I2C1. Addresses are 7-bit. */
#define MYI2C_Tick        10U
#define MYI2C_Buffer_Size 20U
#define MinReadTim        500U
#define PowerOnTim        10U
#define MeasureTim        150U
#define SENSOR_IDLE       0U
#define SENSOR_MEASURE    1U
#define SENSOR_COMPLETE   2U

/* ErrFlag: 0 = valid reading, 1 = no reading / I2C error, 2 = CRC or status error. */
typedef struct
{
    unsigned char Adrr;
    unsigned int timcnt;
    unsigned char ErrFlag;
    unsigned char Step;
    unsigned int SetRTim;
    unsigned char SendByte[MYI2C_Buffer_Size];
    unsigned char ReadByte[MYI2C_Buffer_Size];
    float RH;
    float T;
} MYI2C_Struct;

extern MYI2C_Struct SENx;

void MYI2C_Init(MYI2C_Struct *pst, unsigned int ReadTimMS, unsigned char xAddr);
void MYI2C_Handle(MYI2C_Struct *pst);
/* Called from MYI2C_Handle once per finished attempt, with ErrFlag indicating validity. */
void MYI2C_MeasurementComplete(const MYI2C_Struct *pst);
unsigned char MYI2C_READ_FUNC(MYI2C_Struct *pst, unsigned char device_addr,
                               unsigned char register_addr, unsigned char *pDat, unsigned char len);
unsigned char MYI2C_WRITE_FUNC(MYI2C_Struct *pst, unsigned char device_addr,
                                unsigned char register_addr, unsigned char *pDat, unsigned char len);
unsigned char CheckCrc8(unsigned char *pDat, unsigned char Lenth);

#endif
