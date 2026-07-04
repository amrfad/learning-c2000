#include "F28x_Project.h"
#include "adc.h"

#define BUFFER_SIZE 1000
Uint16 hasil[BUFFER_SIZE];

int main(void) {

    // Init sistem
    InitSysCtrl();

    /* pengaturan untuk EPwm */
    EALLOW;

    // Memberitahu counter pada register EPwm1 untuk menghitung naik
    EPwm1Regs.TBCTL.bit.CTRMODE = TB_COUNT_UPDOWN;

//    EPwm1Regs.TBCTL.bit.CLKDIV = 7;
//    EPwm1Regs.TBCTL.bit.HSPCLKDIV = 7;

    // Mengatur periode Pwm
    EPwm1Regs.TBPRD = 5000;

//    // Mengatur duty untuk mengatur CMPA
//    float duty = 0.5f;
//
//    // Mengatur threshold
//    EPwm1Regs.CMPA.bit.CMPA = EPwm1Regs.TBPRD / 2 * duty;

    EDIS;

    // Mengaktifkan pulse SOCA
    EPwm1Regs.ETSEL.bit.SOCAEN = 1;

    // Mengatur agar pulse SOCA dibuat ketika counter TBCTR sama dengan 0 atau PRD
    EPwm1Regs.ETSEL.bit.SOCASEL = ET_CTR_PRDZERO;

    // menghasilkan pulse SOCA sejak event pertama
    EPwm1Regs.ETPS.bit.SOCAPRD = ET_1ST;


    /* pengaturan untuk EPwm */
    EALLOW;

    // Prescaler - pembagi clock - menurunkan kecepatan clock sebelum masuk ke ADC
    AdcaRegs.ADCCTL2.bit.PRESCALE = 1; // Input Clock / 4.0

    // Set to single mode, 12 bit resolution
    AdcSetMode(ADC_ADCA, ADC_RESOLUTION_12BIT, ADC_SIGNALMODE_SINGLE);

    // Mengatur agar interrupt dikirim setelah konversi ke digital selesai
    AdcaRegs.ADCCTL1.bit.INTPULSEPOS = 1;

    // menonaktifkan mode power down pada sirkuit analog (mengaktifkan sirkuit analog)
    AdcaRegs.ADCCTL1.bit.ADCPWDNZ = 1;

    EDIS;

    DELAY_US(1000);

    EALLOW;

    // mengatur channel yang akan di-convert menjadi ADCIN4
    AdcaRegs.ADCSOC0CTL.bit.CHSEL = 4;

    // mengatur window untuk sample and hold 64 (yaitu 63 + 1) SYSCLK cycle
    AdcaRegs.ADCSOC0CTL.bit.ACQPS = 14;

    // mengatur agar trigger datang dari software
    AdcaRegs.ADCSOC0CTL.bit.TRIGSEL = ADC_TRIGGER_EPWM1_SOCA;

    // mengatur agar ketika SOC0 selesai bisa set flag ADCINT1
    AdcaRegs.ADCINTSEL1N2.bit.INT1SEL = 0;

    // mengaktifkan interrupt ADCINT1
    AdcaRegs.ADCINTSEL1N2.bit.INT1E = 1;

    // memastikan flag ADCINT1 bersih dari awal
    AdcaRegs.ADCINTFLGCLR.bit.ADCINT1 = 1;

    EDIS;

    int counter;
    for (counter = 0;1;counter++) {
        // trigger langsung secara manual dari CPU
//        AdcaRegs.ADCSOCFRC1.bit.SOC0 = 1;

//        // memeriska flag secara berulang untuk menunggu ADC interrupt pulse dibuat (proses ADC selesai)
        while(AdcaRegs.ADCINTFLG.bit.ADCINT1 == 0);
//
//        // clear kembali flag ADCINT1
        AdcaRegs.ADCINTFLGCLR.bit.ADCINT1 = 1;
//
//        // menyimpan hasil dari register ADC Result ke RAM
        hasil[counter % BUFFER_SIZE] = AdcaResultRegs.ADCRESULT0;
//
//        // pause untuk debug
//        asm("   ESTOP0");
    }
}
