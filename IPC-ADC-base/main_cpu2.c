#include "F28x_Project.h"
#include "F2837xD_Ipc_drivers.h"

#define CPU02TOCPU01_PASSMSG  0x0003FBF4     // CPU02 to CPU01 MSG RAM offsets

volatile tIpcController g_sIpcController1;
volatile uint16_t ErrorFlag;
volatile uint16_t *data_terima;
#define BUFFER_SIZE 1000
uint16_t hasil_adc[BUFFER_SIZE];

__interrupt void CPU01toCPU02IPC0IntHandler(void);

void main(void) {
    uint32_t *pulMsgRam;

    DINT;
    InitPieCtrl();
    IER = 0x0000;
    IFR = 0x0000;
    InitPieVectTable();

    EALLOW;
    PieVectTable.IPC0_INT = &CPU01toCPU02IPC0IntHandler;
    EDIS;

    IPCInitialize(&g_sIpcController1, IPC_INT0, IPC_INT0);

    IER |= M_INT1;

    PieCtrlRegs.PIEIER1.bit.INTx13 = 1;   // CPU1 to CPU2 INT0

    EINT;   // Enable Global interrupt INTM
    ERTM;   // Enable Global realtime interrupt DBGM

    ErrorFlag = 0;

    EALLOW;
    MemCfgRegs.GSxMSEL.bit.MSEL_GS0 = 0;
    EDIS;

    pulMsgRam = (void *)CPU02TOCPU01_PASSMSG;
    pulMsgRam[0] = (uint32_t)&data_terima;

    IpcRegs.IPCSET.bit.IPC17 = 1;

    for(;;)
    {
        if (ErrorFlag == 1)
        {
            for(;;){}
        }

        memcpy(hasil_adc, data_terima, BUFFER_SIZE);
    }
}

__interrupt void CPU01toCPU02IPC0IntHandler(void) {
    tIpcMessage sMessage;

    while(IpcGet(&g_sIpcController1, &sMessage, DISABLE_BLOCKING)!= STATUS_FAIL)
    {
        switch (sMessage.ulcommand)
        {
            case IPC_DATA_WRITE:
                IPCRtoLDataWrite(&sMessage);
                IpcRegs.IPCSET.bit.IPC17 = 1;
                break;
            default:
                ErrorFlag = 1;
                break;
        }
    }

    IpcRegs.IPCACK.bit.IPC0 = 1;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}
