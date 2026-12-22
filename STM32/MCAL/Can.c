/**
 * @file    Can.c
 * @brief   bxCAN driver - register level.
 *
 *  - Pins: CAN_RX PB8, CAN_TX PB9 (remap done in Port_Init).
 *  - Bit timing @ APB1 36 MHz: BRP=4 -> tq = 1/9 MHz, 1+14+3 = 18 tq -> 500 kbit/s, SP 83.3 %
 *               @ APB1 32 MHz: BRP=4 -> tq = 1/8 MHz, 1+13+2 = 16 tq -> 500 kbit/s, SP 87.5 %
 *  - ABOM: automatic bus-off recovery. TXFP: mailboxes sent in request order
 *    (mandatory for ISO-TP consecutive frames).
 *  - RX: FIFO0 interrupt -> software ring buffer -> Can_MainFunction_Read().
 *  - CAN_LOOPBACK = 1 (Makefile): silent loopback, test without transceiver/bus.
 */
#include "Can.h"
#include "CanIf_Cbk.h"
#include "Mcu.h"
#include "Stm32f103_Reg.h"

#define CAN_RX_RING_SIZE   16u     /* power of 2 */
#define CAN_INIT_TIMEOUT   0x100000u

typedef struct {
    uint16 id;
    uint8  dlc;
    uint8  data[8];
} Can_RxFrameType;

static Can_RxFrameType  can_rxRing[CAN_RX_RING_SIZE];
static volatile uint8   can_rxHead = 0u;   /* written by ISR  */
static volatile uint8   can_rxTail = 0u;   /* read by main    */
static volatile uint32  can_rxOverrun = 0u;
static PduIdType        can_txPduOfMailbox[3];
static boolean          can_txBusy[3];
static boolean          can_initialized = FALSE;

/* ------------------------------------------------------------------ ISR */
void USB_LP_CAN1_RX0_IRQHandler(void)
{
    while ((CAN1->RF0R & CAN_RF0R_FMP0_MSK) != 0u) {
        uint32 rir  = CAN1->sFIFOMailBox[0].RIR;
        uint32 rdtr = CAN1->sFIFOMailBox[0].RDTR;
        uint32 rdlr = CAN1->sFIFOMailBox[0].RDLR;
        uint32 rdhr = CAN1->sFIFOMailBox[0].RDHR;
        uint8  next = (uint8)((can_rxHead + 1u) & (CAN_RX_RING_SIZE - 1u));

        CAN1->RF0R = CAN_RF0R_RFOM0;   /* release FIFO output mailbox */

        if (((rir & (CAN_RIR_IDE | CAN_RIR_RTR)) == 0u) && (next != can_rxTail)) {
            Can_RxFrameType *f = &can_rxRing[can_rxHead];
            f->id  = (uint16)(rir >> 21);
            f->dlc = (uint8)(rdtr & 0xFu);
            if (f->dlc > 8u) { f->dlc = 8u; }
            f->data[0] = (uint8)rdlr;         f->data[1] = (uint8)(rdlr >> 8);
            f->data[2] = (uint8)(rdlr >> 16); f->data[3] = (uint8)(rdlr >> 24);
            f->data[4] = (uint8)rdhr;         f->data[5] = (uint8)(rdhr >> 8);
            f->data[6] = (uint8)(rdhr >> 16); f->data[7] = (uint8)(rdhr >> 24);
            can_rxHead = next;
        } else if (next == can_rxTail) {
            can_rxOverrun++;
        } else {
            /* extended / remote frame: ignored */
        }
    }
    if ((CAN1->RF0R & CAN_RF0R_FOVR0) != 0u) {
        CAN1->RF0R = CAN_RF0R_FOVR0;
        can_rxOverrun++;
    }
}

/* ------------------------------------------------------------------ API */
Std_ReturnType Can_Init(const uint16 *rxIds, uint8 numIds)
{
    uint32 t;
    uint8  i;
    uint32 btr;
    uint16 ids[CAN_MAX_RX_FILTER_IDS];

    if ((numIds == 0u) || (numIds > CAN_MAX_RX_FILTER_IDS)) { return E_NOT_OK; }

    RCC->APB1ENR  |= RCC_APB1ENR_CAN1EN;
    RCC->APB1RSTR |= RCC_APB1RSTR_CAN1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_CAN1RST;

    /* Enter init mode, leave sleep */
    CAN1->MCR = CAN_MCR_INRQ;
    for (t = 0u; (t < CAN_INIT_TIMEOUT) && ((CAN1->MSR & CAN_MSR_INAK) == 0u); t++) { }
    if ((CAN1->MSR & CAN_MSR_INAK) == 0u) { return E_NOT_OK; }

    CAN1->MCR = CAN_MCR_INRQ | CAN_MCR_ABOM | CAN_MCR_TXFP;

    /* BTR = SJW[25:24] | TS2[22:20] | TS1[19:16] | BRP[9:0] (all -1) */
    if (Mcu_GetApb1Freq() == 36000000u) {
        btr = (0u << 24) | ((3u - 1u) << 20) | ((14u - 1u) << 16) | (4u - 1u);
    } else {                                           /* 32 MHz (HSI fallback) */
        btr = (0u << 24) | ((2u - 1u) << 20) | ((13u - 1u) << 16) | (4u - 1u);
    }
#if defined(CAN_LOOPBACK) && (CAN_LOOPBACK == 1)
    btr |= CAN_BTR_LBKM | CAN_BTR_SILM;
#endif
    CAN1->BTR = btr;

    /* Filters: 16-bit identifier list mode, banks 0..1 -> FIFO0.
     * 16-bit layout: STDID[10:0] << 5 | RTR << 4 | IDE << 3 */
    for (i = 0u; i < CAN_MAX_RX_FILTER_IDS; i++) {
        ids[i] = rxIds[(i < numIds) ? i : (uint8)(numIds - 1u)];   /* pad with last ID */
    }
    CAN1->FMR  |= CAN_FMR_FINIT;
    CAN1->FA1R &= ~0x3u;
    CAN1->FM1R |= 0x3u;          /* list mode    */
    CAN1->FS1R &= ~0x3u;         /* 16-bit scale */
    CAN1->FFA1R &= ~0x3u;        /* FIFO0        */
    for (i = 0u; i < 2u; i++) {
        CAN1->sFilterRegister[i].FR1 = ((uint32)ids[i * 4u + 0u] << 5) | (((uint32)ids[i * 4u + 1u] << 5) << 16);
        CAN1->sFilterRegister[i].FR2 = ((uint32)ids[i * 4u + 2u] << 5) | (((uint32)ids[i * 4u + 3u] << 5) << 16);
    }
    CAN1->FA1R |= 0x3u;
    CAN1->FMR  &= ~CAN_FMR_FINIT;

    can_rxHead = 0u; can_rxTail = 0u; can_rxOverrun = 0u;
    for (i = 0u; i < 3u; i++) { can_txBusy[i] = FALSE; }

    /* RX interrupt */
    CAN1->IER = CAN_IER_FMPIE0;
    NVIC_IPR_BYTE(IRQN_USB_LP_CAN1_RX0) = 0x40u;
    NVIC_ISER(IRQN_USB_LP_CAN1_RX0 >> 5) = 1u << (IRQN_USB_LP_CAN1_RX0 & 31u);

    /* Leave init mode (needs 11 recessive bits on the bus) */
    CAN1->MCR &= ~CAN_MCR_INRQ;
    for (t = 0u; (t < CAN_INIT_TIMEOUT) && ((CAN1->MSR & CAN_MSR_INAK) != 0u); t++) { }

    can_initialized = TRUE;
    return ((CAN1->MSR & CAN_MSR_INAK) == 0u) ? E_OK : E_NOT_OK;
}

void Can_DeInit(void)
{
    NVIC_ICER(IRQN_USB_LP_CAN1_RX0 >> 5) = 1u << (IRQN_USB_LP_CAN1_RX0 & 31u);
    NVIC_ICPR(IRQN_USB_LP_CAN1_RX0 >> 5) = 1u << (IRQN_USB_LP_CAN1_RX0 & 31u);
    RCC->APB1RSTR |= RCC_APB1RSTR_CAN1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_CAN1RST;
    RCC->APB1ENR  &= ~RCC_APB1ENR_CAN1EN;
    can_initialized = FALSE;
}

Can_ReturnType Can_Write(PduIdType pduId, uint16 canId, uint8 dlc, const uint8 *data)
{
    static const uint32 tmeMask[3] = { CAN_TSR_TME0, CAN_TSR_TME1, CAN_TSR_TME2 };
    uint8 mb;
    Can_ReturnType ret = CAN_BUSY;

    if ((can_initialized == FALSE) || (dlc > 8u)) { return CAN_NOT_OK; }

    for (mb = 0u; mb < 3u; mb++) {
        if (((CAN1->TSR & tmeMask[mb]) != 0u) && (can_txBusy[mb] == FALSE)) {
            CAN_TxMailBox_Type *m = &CAN1->sTxMailBox[mb];
            m->TIR  = (uint32)(canId & 0x7FFu) << 21;
            m->TDTR = dlc;
            m->TDLR = (uint32)data[0] | ((uint32)data[1] << 8) | ((uint32)data[2] << 16) | ((uint32)data[3] << 24);
            m->TDHR = (uint32)data[4] | ((uint32)data[5] << 8) | ((uint32)data[6] << 16) | ((uint32)data[7] << 24);
            can_txPduOfMailbox[mb] = pduId;
            can_txBusy[mb] = TRUE;
            m->TIR |= CAN_TIR_TXRQ;
            ret = CAN_OK;
            break;
        }
    }
    return ret;
}

void Can_MainFunction_Write(void)
{
    static const uint32 rqcp[3] = { CAN_TSR_RQCP0, CAN_TSR_RQCP1, CAN_TSR_RQCP2 };
    static const uint32 txok[3] = { CAN_TSR_TXOK0, CAN_TSR_TXOK1, CAN_TSR_TXOK2 };
    uint8 mb;
    uint32 tsr = CAN1->TSR;

    for (mb = 0u; mb < 3u; mb++) {
        if ((can_txBusy[mb] == TRUE) && ((tsr & rqcp[mb]) != 0u)) {
            boolean ok = ((tsr & txok[mb]) != 0u) ? TRUE : FALSE;
            CAN1->TSR = rqcp[mb];          /* write 1 to clear RQCP/TXOK/ALST/TERR */
            can_txBusy[mb] = FALSE;
            if (ok == TRUE) { CanIf_TxConfirmation(can_txPduOfMailbox[mb]); }
        }
    }
}

void Can_MainFunction_Read(void)
{
    while (can_rxTail != can_rxHead) {
        Can_RxFrameType *f = &can_rxRing[can_rxTail];
        CanIf_RxIndication(f->id, f->dlc, f->data);
        can_rxTail = (uint8)((can_rxTail + 1u) & (CAN_RX_RING_SIZE - 1u));
    }
}

boolean Can_IsBusOff(void)
{
    return ((CAN1->ESR & CAN_ESR_BOFF) != 0u) ? TRUE : FALSE;
}

uint32 Can_GetRxOverrunCount(void)
{
    return can_rxOverrun;
}
