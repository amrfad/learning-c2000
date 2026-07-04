#include "F28x_Project.h"
#include "driverlib.h"
#include "F2837xD_Ipc_drivers.h"
//#include "device.h"

#define CPU02TOCPU01_PASSMSG  0x0003FBF4     // CPU02 to CPU01 MSG RAM offsets

volatile tIpcController g_sIpcController1;
volatile uint16_t ErrorFlag;
volatile uint16_t *data_terima;
#define BUFFER_SIZE 1000
uint16_t hasil_adc[BUFFER_SIZE];

__interrupt void CPU01toCPU02IPC0IntHandler(void);
__interrupt void cputimer_isr(void);
uint16_t uintToStr(uint16_t val, char *buf);

void main(void) {
    uint32_t *pulMsgRam;

    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_SCIB);

    InitCpuTimers();
    ConfigCpuTimer(&CpuTimer0, 200, 1000000);

    // Configuration for the SCI Tx pin.
    GPIO_setMasterCore(18U, GPIO_CORE_CPU2);
    GPIO_setPinConfig(GPIO_18_SCITXDB);
    GPIO_setDirectionMode(18U, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(18U, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(18U, GPIO_QUAL_ASYNC);

    DINT;
    InitPieCtrl();
    IER = 0x0000;
    IFR = 0x0000;
    InitPieVectTable();

    EALLOW;
    PieVectTable.IPC0_INT = &CPU01toCPU02IPC0IntHandler;
    PieVectTable.TIMER0_INT = &cputimer_isr;
    EDIS;

    IPCInitialize(&g_sIpcController1, IPC_INT0, IPC_INT0);

    IER |= M_INT1;

    PieCtrlRegs.PIEIER1.bit.INTx13 = 1;   // CPU1 to CPU2 INT0
    PieCtrlRegs.PIEIER1.bit.INTx7 = 1;    // CPU Timer INT0

    EINT;   // Enable Global interrupt INTM
    ERTM;   // Enable Global realtime interrupt DBGM

    SCI_performSoftwareReset(SCIB_BASE);
    SCI_setConfig(SCIB_BASE, 50000000, 9600, (SCI_CONFIG_WLEN_8 |
                                                        SCI_CONFIG_STOP_ONE |
                                                        SCI_CONFIG_PAR_NONE));
    SCI_enableModule(SCIB_BASE);

    ErrorFlag = 0;

    EALLOW;
    MemCfgRegs.GSxMSEL.bit.MSEL_GS0 = 0;
    EDIS;

    pulMsgRam = (void *)CPU02TOCPU01_PASSMSG;
    pulMsgRam[0] = (uint32_t)&data_terima;

    IpcRegs.IPCSET.bit.IPC17 = 1;
    CpuTimer0Regs.TCR.bit.TSS = 0;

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

__interrupt void cputimer_isr(void) {
    char buf[8];
    uint16_t len = uintToStr(hasil_adc[0], buf);
    buf[len++] = '\r';
    buf[len++] = '\n';
    SCI_writeCharArray(SCIB_BASE, (uint16_t*)buf, len);

    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}

uint16_t uintToStr(uint16_t val, char *buf)
{
    char temp[6];
    uint16_t i = 0, j = 0;

    if (val == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return 1;
    }

    while (val > 0) {
        temp[j++] = (val % 10) + '0';
        val /= 10;
    }

    while (j > 0) {
        buf[i++] = temp[--j];
    }
    buf[i] = '\0';
    return i;
}
