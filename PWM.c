//
// Included Files
//
#include "F28x_Project.h"
#include "driverlib.h"
#include "device.h"

Uint16 DEBUG_CMPA = 750;
Uint16 DEBUG_TBPRD = 2000;

//
// Main
//
void main(void)
{
   // Init sistem
   InitSysCtrl();

   // Buka proteksi
   EALLOW;

   // Memilih fungsi pin GPIO0 sebagai EPWM
   GpioCtrlRegs.GPAMUX1.bit.GPIO0 = 1;

   // Memberitahu counter pada register EPwm1 untuk menghitung naik
   EPwm1Regs.TBCTL.bit.CTRMODE = 0;

   // Mengatur periode Pwm ke 2000
   EPwm1Regs.TBPRD = 2000;

   // Mengatur threshold untuk mengatur pin GPIO0 toggle ke HIGH
   EPwm1Regs.CMPA.bit.CMPA = 1000;

   // set pin ke LOW saat counter = 0
   EPwm1Regs.AQCTLA.bit.ZRO = 1;

   // set pin ke HIGH saat counter = CMPA
   EPwm1Regs.AQCTLA.bit.CAU = 2;

   // Tutup kembali proteksi
   EDIS;

   // loop selamanya
   for(;;) {
       EPwm1Regs.CMPA.bit.CMPA = DEBUG_CMPA;
       EPwm1Regs.TBPRD = DEBUG_TBPRD;
   }
}

//
// End of File
//