#include "F28x_Project.h"
#include "F2837xD_Ipc_drivers.h"

#define CPU02TOCPU01_PASSMSG  0x0003FBF4     // CPU02 to CPU01 MSG RAM offsets

volatile tIpcController g_sIpcController1;
volatile uint16_t ErrorFlag;

#define BUFFER_SIZE 1000
uint16_t hasil[BUFFER_SIZE];
int counter = 0;

#pragma DATA_SECTION (hasil, "ramgs0")

__interrupt void eoc_isr(void);

void main(void) {
    uint32_t *pulMsgRam;

    uint32_t alamat_asli = (uint32_t)&hasil; // for debug purpose

    InitSysCtrl();

    EALLOW;
    EPwm1Regs.TBCTL.bit.CTRMODE = TB_COUNT_UPDOWN;
    EPwm1Regs.TBPRD = 5000;
    EDIS;

    EPwm1Regs.ETSEL.bit.SOCAEN = 1;
    EPwm1Regs.ETSEL.bit.SOCASEL = ET_CTR_PRDZERO;
    EPwm1Regs.ETPS.bit.SOCAPRD = ET_1ST;

    EALLOW;
    AdcaRegs.ADCCTL2.bit.PRESCALE = 6;
    //                  12 BIT
    AdcSetMode(ADC_ADCA, 0x00U, ADC_SIGNALMODE_SINGLE);
    AdcaRegs.ADCCTL1.bit.INTPULSEPOS = 1;
    AdcaRegs.ADCCTL1.bit.ADCPWDNZ = 1;
    EDIS;

    DELAY_US(1000);

    EALLOW;
    AdcaRegs.ADCSOC0CTL.bit.CHSEL = 4;
    AdcaRegs.ADCSOC0CTL.bit.ACQPS = 14;
    AdcaRegs.ADCSOC0CTL.bit.TRIGSEL = 5U;
    AdcaRegs.ADCINTSEL1N2.bit.INT1SEL = 0;
    AdcaRegs.ADCINTSEL1N2.bit.INT1E = 1;
    AdcaRegs.ADCINTFLGCLR.bit.ADCINT1 = 1;
    EDIS;

    DINT;
    InitPieCtrl();
    IER = 0x0000;
    IFR = 0x0000;
    InitPieVectTable();

    EALLOW;
    PieVectTable.ADCA1_INT = &eoc_isr;
    EDIS;

    PieCtrlRegs.PIEIER1.bit.INTx1 = 1;

    IPCInitialize(&g_sIpcController1, IPC_INT0, IPC_INT0);

    IER |= M_INT1;
    EINT;   // Enable Global interrupt INTM
    ERTM;   // Enable Global realtime interrupt DBGM

    EALLOW;
    DevCfgRegs.CPUSEL5.bit.SCI_B = 1;
    GPIO_SetupPinOptions(18, GPIO_OUTPUT, GPIO_ASYNC);
    GPIO_SetupPinMux(18, GPIO_MUX_CPU2, 2);
    EDIS;

    EALLOW;
    MemCfgRegs.GSxMSEL.bit.MSEL_GS0 = 0;
    EDIS;

    pulMsgRam = (void *)CPU02TOCPU01_PASSMSG;

    while(IpcRegs.IPCSTS.bit.IPC17 != 1) {}
    IpcRegs.IPCACK.bit.IPC17 = 1;

    IPCLtoRDataWrite(&g_sIpcController1, pulMsgRam[0], (uint16_t)&hasil,
                     IPC_LENGTH_16_BITS, ENABLE_BLOCKING, NO_FLAG);

    for(;;){}
}

__interrupt void eoc_isr(void) {
//    hasil[counter++ % BUFFER_SIZE] = AdcaResultRegs.ADCRESULT0;
    hasil[counter++ % BUFFER_SIZE] = counter;
    AdcaRegs.ADCINTFLGCLR.bit.ADCINT1 = 1;
    PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
}

