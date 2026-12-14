/******************************************************************************
 * ECE 520/L - Lab 5: Interrupt Generator
 * Task 6.1 - Menu-driven test program for the Interrupt Generator AXI IP
 *
 * Commands (serial terminal, 115200 baud):
 *   1 - Generate an interrupt (write GEN_INT_REG)
 *   2 - Enable interrupts     (INT_EN_REG = 1)
 *   3 - Disable interrupts    (INT_EN_REG = 0)
 *   4 - Clear interrupt       (write INT_CLR_REG)
 *   5 - Print registers and interrupt count
 *   6 - Clear the interrupt counter
 *   h - Display the menu
 *
 * The ISR increments the interrupt counter, prints a message, and clears the
 * interrupt through INT_CLR_REG.
 ******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include "platform.h"
#include "xparameters.h"
#include "xparameters_ps.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "xscugic.h"
#include "xil_exception.h"
#include "xstatus.h"


#define STUDENT_NAME        "Sammy Hamed"

#define INTR_GEN_BASEADDR   (0x43C00000)
#define INTC_DEVICE_ID      XPAR_SCUGIC_SINGLE_DEVICE_ID
#define INTR_GEN_INTR_ID    XPS_FPGA0_INT_ID

#define FPGA_REV_REG        0x00
#define INT_EN_REG          0x04
#define INT_CLR_REG         0x08
#define INT_STAT_REG        0x0C
#define GEN_INT_REG         0x10

#define BIT0_MASK           0x00000001

static XScuGic IntcInst;
static volatile uint32_t g_interrupt_count = 0;

/* ------------------------- Register access helpers ------------------------ */

static inline void IntrGen_WriteReg(uint32_t offset, uint32_t value)
{
    Xil_Out32(INTR_GEN_BASEADDR + offset, value);
}

static inline uint32_t IntrGen_ReadReg(uint32_t offset)
{
    return Xil_In32(INTR_GEN_BASEADDR + offset);
}

static void IntrGen_EnableInterrupt(void)
{
    IntrGen_WriteReg(INT_EN_REG, BIT0_MASK);
}

static void IntrGen_DisableInterrupt(void)
{
    IntrGen_WriteReg(INT_EN_REG, 0x00000000);
}

static void IntrGen_ClearInterrupt(void)
{
    IntrGen_WriteReg(INT_CLR_REG, BIT0_MASK);
}

static void IntrGen_GenerateInterrupt(void)
{
    IntrGen_WriteReg(GEN_INT_REG, BIT0_MASK);
}

static void PrintRegisters(void)
{
    xil_printf("[Offset: 0x%02X] INT_EN_REG = 0x%08X\r\n", INT_EN_REG, (uint32_t)IntrGen_ReadReg(INT_EN_REG));
    xil_printf("[Offset: 0x%02X] INT_STAT_REG = 0x%08X\r\n", INT_STAT_REG, (uint32_t)IntrGen_ReadReg(INT_STAT_REG));
    xil_printf("[Offset: 0x%02X] GEN_INT_REG = 0x%08X\r\n", GEN_INT_REG, (uint32_t)IntrGen_ReadReg(GEN_INT_REG));
}

static void PrintMenu(void)
{
    xil_printf("\r\n===== Interrupt Generator Menu =====\r\n");
    xil_printf("Name: %s\r\n", STUDENT_NAME);
    xil_printf("1 - Generate interrupt\r\n");
    xil_printf("2 - Enable interrupt\r\n");
    xil_printf("3 - Disable interrupt\r\n");
    xil_printf("4 - Clear interrupt\r\n");
    xil_printf("5 - Print registers\r\n");
    xil_printf("6 - Clear the interrupt counter\r\n");
    xil_printf("h - Display the menu\r\n");
    xil_printf("====================================\r\n");
}

/* ------------------------- Interrupt service routine ---------------------- */

static void IntrGen_Isr(void *CallbackRef)
{
    (void)CallbackRef;

    g_interrupt_count++;

    xil_printf("ISR: Interrupt received. Count = %d\r\n", (uint32_t)g_interrupt_count);

    PrintRegisters();

    /* Clear int_out so the level-triggered interrupt is released */
    IntrGen_ClearInterrupt();

    xil_printf("ISR: Interrupt clear command issued.\r\n\n");
}

/* ------------------------- GIC setup -------------------------------------- */

static int SetupInterruptSystem(XScuGic *IntcInstancePtr)
{
    int status;
    XScuGic_Config *IntcConfig;

    IntcConfig = XScuGic_LookupConfig(INTC_DEVICE_ID);
    if (IntcConfig == NULL)
    {
        return XST_FAILURE;
    }

    status = XScuGic_CfgInitialize(IntcInstancePtr, IntcConfig, IntcConfig->CpuBaseAddress);
    if (status != XST_SUCCESS)
    {
        return XST_FAILURE;
    }

    /* Priority 0xA0, trigger type 0x3 (rising edge) */
    XScuGic_SetPriorityTriggerType(IntcInstancePtr, INTR_GEN_INTR_ID, 0xA0, 0x3);

    status = XScuGic_Connect(IntcInstancePtr, INTR_GEN_INTR_ID, (Xil_InterruptHandler)IntrGen_Isr, NULL);
    if (status != XST_SUCCESS)
    {
        return XST_FAILURE;
    }

    XScuGic_Enable(IntcInstancePtr, INTR_GEN_INTR_ID);

    Xil_ExceptionInit();
    Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_INT, (Xil_ExceptionHandler)XScuGic_InterruptHandler, IntcInstancePtr);
    Xil_ExceptionEnable();

    return XST_SUCCESS;
}

/* ------------------------- Main ------------------------------------------- */

int main(void)
{
    int status;
    char cmd;

    init_platform();

    xil_printf("\r\nInterrupt Generator Menu Program - %s\r\n\n", STUDENT_NAME);
    xil_printf("Base Address: 0x%08X\r\n", (uint32_t)INTR_GEN_BASEADDR);
    xil_printf("Interrupt ID: %d\r\n", (uint32_t)INTR_GEN_INTR_ID);

    status = SetupInterruptSystem(&IntcInst);
    if (status != XST_SUCCESS)
    {
        xil_printf("ERROR: Interrupt setup failed\r\n");
        cleanup_platform();
        return -1;
    }
    xil_printf("GIC setup complete\r\n\n");

    xil_printf("[Offset: 0x%02X] FPGA_REV_REG = 0x%08X\r\n", FPGA_REV_REG, (uint32_t)IntrGen_ReadReg(FPGA_REV_REG));

    /* Start from a known state: interrupts disabled, nothing pending */
    IntrGen_DisableInterrupt();
    IntrGen_ClearInterrupt();
    g_interrupt_count = 0;

    PrintMenu();

    while (1)
    {
        xil_printf("Enter command: ");

        /* Wait for a key, ignoring Enter */
        do
        {
            cmd = inbyte();
        } while ((cmd == '\r') || (cmd == '\n'));
        xil_printf("%c\r\n", cmd);

        switch (cmd)
        {
            case '1':
                xil_printf("Generating interrupt...\r\n");
                IntrGen_GenerateInterrupt();
                /* If int_en is 1, the ISR runs and prints its messages here */
                break;

            case '2':
                IntrGen_EnableInterrupt();
                xil_printf("Interrupt enabled.\r\n");
                xil_printf("[Offset: 0x%02X] INT_EN_REG = 0x%08X\r\n\n", INT_EN_REG, (uint32_t)IntrGen_ReadReg(INT_EN_REG));
                break;

            case '3':
                IntrGen_DisableInterrupt();
                xil_printf("Interrupt disabled.\r\n");
                xil_printf("[Offset: 0x%02X] INT_EN_REG = 0x%08X\r\n\n", INT_EN_REG, (uint32_t)IntrGen_ReadReg(INT_EN_REG));
                break;

            case '4':
                IntrGen_ClearInterrupt();
                xil_printf("Interrupt cleared.\r\n");
                xil_printf("[Offset: 0x%02X] INT_STAT_REG = 0x%08X\r\n\n", INT_STAT_REG, (uint32_t)IntrGen_ReadReg(INT_STAT_REG));
                break;

            case '5':
                PrintRegisters();
                xil_printf("Interrupt Count = %d\r\n\n", (uint32_t)g_interrupt_count);
                break;

            case '6':
                g_interrupt_count = 0;
                xil_printf("Interrupt counter cleared. Interrupt Count = %d\r\n\n", (uint32_t)g_interrupt_count);
                break;

            case 'h':
            case 'H':
                PrintMenu();
                break;

            default:
                xil_printf("Invalid command. Press 'h' to display the menu.\r\n\n");
                break;
        }
    }

    cleanup_platform();
    return 0;
}
