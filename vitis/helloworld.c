#include <stdio.h>
#include "platform.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xil_io.h"
#include "xintc.h"
#include "xil_exception.h"
#include "xuartlite_l.h"
#include "sleep.h"

/* === 1. DIA CHI & THANH GHI PHAN CUNG (design_1) === */
#define WDT_BASE          XPAR_WATCHDOG_IP_0_S00_AXI_BASEADDR
#define GPIO_BASE         XPAR_AXI_GPIO_0_BASEADDR

#define WDT_CTRL_OFFSET   0x00  // Bit 0: EN | Bit 1: MODE (0=IRQ, 1=RST) | Bit 2: IRQ_CLR
#define WDT_LOAD_OFFSET   0x04  // Gia tri nap dem nguoc
#define WDT_KICK_OFFSET   0x08  // Ghi 0x5A5A5A5A de KICK; Doc ra gia tri dem hien tai
#define WDT_STAT_OFFSET   0x0C  // Bit 0: TIMEOUT_FLAG | Bit 1: WDT_IRQ

#define WDT_KICK_KEY      0x5A5A5A5A
#define WDT_TIMEOUT_3S    300000000U  // Clock 100 MHz -> 3 giay

#define INTC_DEVICE_ID    XPAR_INTC_0_DEVICE_ID
#define WDT_IRQ_ID        0           // In0 cua microblaze_0_xlconcat

XIntc Intc;
volatile int g_irq_flag = 0;

/* === 2. HAM PHUC VU NGAT (ISR) KHI TIMEOUT O MODE 0 === */
void WdtIrqHandler(void *CallbackRef) {
    g_irq_flag = 1;

    // Phat xung xoa co ngat (IRQ_CLR = 1 -> 0) va nap lai bo dem ngay lap tuc
    Xil_Out32(WDT_BASE + WDT_CTRL_OFFSET, 0x05);         // EN=1, MODE=0, IRQ_CLR=1
    Xil_Out32(WDT_BASE + WDT_CTRL_OFFSET, 0x01);         // Tra IRQ_CLR ve 0
    Xil_Out32(WDT_BASE + WDT_KICK_OFFSET, WDT_KICK_KEY); // KICK nap lai 3 giay
}

/* === 3. KHOI TAO BO DIEU KHIEN NGAT === */
int SetupInterrupts(void) {
    int Status = XIntc_Initialize(&Intc, INTC_DEVICE_ID);
    if (Status != XST_SUCCESS) return XST_FAILURE;

    Status = XIntc_Connect(&Intc, WDT_IRQ_ID, (XInterruptHandler)WdtIrqHandler, (void *)0);
    if (Status != XST_SUCCESS) return XST_FAILURE;

    Status = XIntc_Start(&Intc, XIN_REAL_MODE);
    if (Status != XST_SUCCESS) return XST_FAILURE;

    XIntc_Enable(&Intc, WDT_IRQ_ID);

    Xil_ExceptionInit();
    Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_INT,
                                 (Xil_ExceptionHandler)XIntc_InterruptHandler,
                                 &Intc);
    Xil_ExceptionEnable();
    return XST_SUCCESS;
}

/* === 4. DUNG KENH GPIO CUA design_1 ===
 * Kenh 1 (0x00 / 0x04): push_buttons_4bits (Input: BTN0..BTN3)
 * Kenh 2 (0x08 / 0x0C): led_4bits          (Output: LD4..LD7)
 */
static inline u32 ReadButtons(void) {
    return Xil_In32(GPIO_BASE + 0x00) & 0x0F;
}

static inline void SetLeds(u32 val) {
    Xil_Out32(GPIO_BASE + 0x08, val & 0x0F);
}

int main() {
    init_platform();

    // Cau hinh huong GPIO: Kenh 1 = Input (BTN), Kenh 2 = Output (LED)
    Xil_Out32(GPIO_BASE + 0x04, 0xFF);
    Xil_Out32(GPIO_BASE + 0x0C, 0x00);
    SetLeds(0x00);

    xil_printf("\r\n============================================\r\n");
    xil_printf("===       SYSTEM BOOTED (Arty A7-35T)    ===\r\n");
    xil_printf("===     CUSTOM WATCHDOG_IP DEMO READY    ===\r\n");
    xil_printf("============================================\r\n");
    xil_printf(" - Binh thuong      : Tu dong KICK moi 1s (LED nhay)\r\n");
    xil_printf(" - BTN0 hoac gui '2': Gia lap treo che do NGAT (MODE=0)\r\n");
    xil_printf(" - BTN1 hoac gui '3': Gia lap treo che do RESET (MODE=1)\r\n\r\n");

    if (SetupInterrupts() != XST_SUCCESS) {
        xil_printf("[WARN] Khoi tao INTC that bai!\r\n");
    }

    // Cau hinh Watchdog: Tat tam -> Nap 3 giay -> Bat che do IRQ (EN=1, MODE=0)
    Xil_Out32(WDT_BASE + WDT_CTRL_OFFSET, 0x00);
    Xil_Out32(WDT_BASE + WDT_LOAD_OFFSET, WDT_TIMEOUT_3S);
    Xil_Out32(WDT_BASE + WDT_CTRL_OFFSET, 0x01);

    u32 led_state = 0;
    u32 kick_count = 0;

    while (1) {
        /* --- KICH BAN 1: HOAT DONG BINH THUONG (KICK MOI 1 GIAY) --- */
        u32 load_reg   = Xil_In32(WDT_BASE + WDT_LOAD_OFFSET);
        u32 cnt_before = Xil_In32(WDT_BASE + WDT_KICK_OFFSET);
        u32 stat_reg   = Xil_In32(WDT_BASE + WDT_STAT_OFFSET);

        Xil_Out32(WDT_BASE + WDT_KICK_OFFSET, WDT_KICK_KEY);
        u32 cnt_after  = Xil_In32(WDT_BASE + WDT_KICK_OFFSET);

        kick_count++;
        led_state = (led_state == 0) ? 0x0F : 0x00;
        SetLeds(led_state);

        xil_printf("[OK #%u] LOAD=%u | BEFORE=%u | AFTER=%u | STAT=0x%X | BTN=0x%X\r\n",
                   kick_count, load_reg, cnt_before, cnt_after, stat_reg, ReadButtons());

        // Cho 1 giay (chia 10 lan x 100ms de bat nut nhan va UART nhay hon)
        for (int t = 0; t < 10; t++) {
            char cmd = 0;
            if (!XUartLite_IsReceiveEmpty(STDIN_BASEADDRESS)) {
                cmd = (char)XUartLite_RecvByte(STDIN_BASEADDRESS);
            }
            u32 btn = ReadButtons();

            /* --- KICH BAN 2: TREO O CHE DO NGAT (MODE = 0) --- */
            if ((btn & 0x01) || (cmd == '2')) {
                xil_printf("\r\n[DEMO 2] Gia lap treo (MODE = IRQ)... Cho 3 giay!\r\n");
                g_irq_flag = 0;
                Xil_Out32(WDT_BASE + WDT_CTRL_OFFSET, 0x01); // EN=1, MODE=0
                Xil_Out32(WDT_BASE + WDT_KICK_OFFSET, WDT_KICK_KEY);
                SetLeds(0x00);

                while (g_irq_flag == 0) {
                    xil_printf("   ... Dang treo, CNT=%u | STAT=0x%X\r\n",
                               Xil_In32(WDT_BASE + WDT_KICK_OFFSET),
                               Xil_In32(WDT_BASE + WDT_STAT_OFFSET));
                    usleep(500000);
                }

                SetLeds(0x05); // Sang xen ke bao da xu ly ngat xong
                xil_printf("[ALERT] WDT TIMEOUT! Da vao ham ngat (ISR) & khoi phuc!\r\n\r\n");
                usleep(1000000);
                break;
            }

            /* --- KICH BAN 3: TREO CUNG O CHE DO RESET (MODE = 1) --- */
            if ((btn & 0x02) || (cmd == '3')) {
                xil_printf("\r\n[DEMO 3] Gia lap treo cung (MODE = RESET)... Cho 3 giay!\r\n");
                Xil_Out32(WDT_BASE + WDT_CTRL_OFFSET, 0x03); // EN=1, MODE=1
                Xil_Out32(WDT_BASE + WDT_KICK_OFFSET, WDT_KICK_KEY);
                SetLeds(0x0F);

                while (1) {
                    xil_printf("   ... Treo cung, sap Reset! CNT=%u\r\n",
                               Xil_In32(WDT_BASE + WDT_KICK_OFFSET));
                    usleep(500000);
                }
            }

            usleep(100000); // 100ms
        }
    }

    cleanup_platform();
    return 0;
}
