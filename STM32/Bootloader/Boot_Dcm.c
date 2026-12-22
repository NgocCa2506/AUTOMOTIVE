/**
 * @file    Boot_Dcm.c
 * @brief   Flash programming sequence (80_CAN_UDS_CONTRACT.md section 7):
 *
 *   10 02 -> 31 01 FF00 -> 34 00 44 <0x08004400> <1024 + AppSize> -> 36 ... -> 37
 *         -> 31 01 FF01 -> 11 01
 *
 *   - FF00 erases App Header page first (image invalid immediately), then the
 *     Application pages; one page per Dcm cycle, NRC 0x78 keeps the tester waiting.
 *   - The first 1024 bytes of the download (App Header page) are kept in RAM.
 *     The App Code is written to flash 0x08004800...
 *   - FF01: header (RAM) valid + ECU ID + size + CRC of the App in flash + vectors
 *           -> write App Header -> clear OTA Flag -> status 00.
 *           Any failure -> header NOT written, OTA Flag kept -> status 01.
 *   - The bootloader region and the DTC region are never touched (Fls windows).
 */
#include "Boot_Dcm.h"
#include "Boot_Ctrl.h"
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Ecu_Cfg.h"
#include "Fls.h"
#include "Mcu.h"
#include "Lib.h"

typedef struct {
    boolean erased;           /* FF00 completed successfully (since entering prog) */
    boolean eraseRunning;
    uint32  eraseAddr;
    boolean dlActive;         /* between 0x34 and 0x37                            */
    boolean dlComplete;       /* 0x37 accepted, FF01 allowed                      */
    uint32  dlSize;
    uint32  dlOffset;
    uint8   nextBsc;
    uint8   lastBsc;
    boolean anyBlock;
} Boot_DlStateType;

static Boot_DlStateType boot;
static uint8            boot_hdrBuf[APP_HEADER_SIZE];

void Boot_Dcm_Init(void)
{
    Lib_MemSet(&boot, 0u, sizeof(boot));
}

/* ----------------------------------------------------- Dcm callouts */
Std_ReturnType DcmCallout_SessionChange(uint8 oldSes, uint8 newSes, Dcm_NegativeResponseCodeType *nrc)
{
    (void)oldSes; (void)nrc;
    Boot_Dcm_Init();                         /* any session change restarts the sequence */
    if (newSes == DCM_DEFAULT_SESSION) {
        /* Tester leaves: valid App -> clear OTA Flag and reset into the App */
        if (Boot_ReleaseToApp() == TRUE) { Dcm_RequestResetAfterResponse(); }
    }
    return E_OK;
}

void DcmCallout_S3Timeout(uint8 oldSes)
{
    (void)oldSes;
    Boot_Dcm_Init();
    if (Boot_ReleaseToApp() == TRUE) {       /* App still valid -> back to the App */
        Mcu_PerformReset();
    }
    /* invalid App: stay in Default session, OTA Flag kept, wait for a new 10 02 */
}

void DcmCallout_PerformReset(void)
{
    Mcu_PerformReset();
}

/* ------------------------------------------------ 0x31 RoutineControl */
static Std_ReturnType Boot_RoutineErase(Dcm_OpStatusType op, Dcm_MsgContextType *msg)
{
    if (op == DCM_INITIAL) {
        Boot_Dcm_Init();
        boot.eraseRunning = TRUE;
        boot.eraseAddr = APP_HEADER_START_ADDR;      /* header first -> image invalid immediately */
        return DCM_E_PENDING;                         /* 7F 31 78 before the CPU stalls          */
    }
    if (boot.eraseAddr < (APP_START_ADDR + APP_MAX_SIZE)) {
        if (Fls_IsBlank(boot.eraseAddr, FLASH_PAGE_SIZE) == FALSE) {
            if (Fls_Erase(boot.eraseAddr, FLASH_PAGE_SIZE) != E_OK) {
                boot.eraseRunning = FALSE;
                msg->resData[3] = 0x01u;              /* routine status: failed */
                return E_OK;
            }
        }
        boot.eraseAddr += FLASH_PAGE_SIZE;
        return DCM_E_PENDING;
    }
    boot.eraseRunning = FALSE;
    boot.erased = TRUE;
    msg->resData[3] = 0x00u;
    return E_OK;
}

static Std_ReturnType Boot_RoutineCheck(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    BootIf_AppHeaderType hdr;
    BootIf_AppStatusType st;

    if (op == DCM_INITIAL) {
        if (boot.dlComplete == FALSE) { *nrc = DCM_E_REQUESTSEQUENCEERROR; return E_NOT_OK; }
        return DCM_E_PENDING;                         /* CRC + header write take ~40 ms */
    }
    boot.dlComplete = FALSE;                          /* one check per download */

    Lib_MemCopy(&hdr, boot_hdrBuf, sizeof(hdr));
    st = BootIf_ValidateHeader(&hdr, (uint8)ECU_ID);
    if ((st == BOOTIF_APP_OK) && (hdr.appSize != (boot.dlSize - APP_HEADER_SIZE))) { st = BOOTIF_APP_BAD_LAYOUT; }
    if (st == BOOTIF_APP_OK) { st = BootIf_CheckImage(&hdr); }
    if (st == BOOTIF_APP_OK) {
        if ((Fls_Write(APP_HEADER_START_ADDR, boot_hdrBuf, APP_HEADER_SIZE) != E_OK) ||
            (BootIf_CheckApp((uint8)ECU_ID) != BOOTIF_APP_OK)) {
            st = BOOTIF_APP_NO_HEADER;
        }
    }
    if (st == BOOTIF_APP_OK) {
        (void)BootIf_ClearProgRequest();
        msg->resData[3] = 0x00u;
    } else {
        msg->resData[3] = 0x01u;                      /* OTA Flag kept -> retry possible */
    }
    return E_OK;
}

Std_ReturnType Boot_SvcRoutineControl(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint16 rid;

    if (msg->reqDataLen < 3u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    if (msg->reqData[0] != 0x01u) { *nrc = DCM_E_SUBFUNCTIONNOTSUPPORTED; return E_NOT_OK; }   /* startRoutine only */
    rid = Lib_GetU16BE(&msg->reqData[1]);
    if ((rid != BOOT_RID_ERASE_MEMORY) && (rid != BOOT_RID_CHECK_PROGRAMMING)) {
        *nrc = DCM_E_REQUESTOUTOFRANGE;
        return E_NOT_OK;
    }
    if (msg->reqDataLen != 3u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }

    msg->resData[0] = 0x01u;
    msg->resData[1] = msg->reqData[1];
    msg->resData[2] = msg->reqData[2];
    msg->resDataLen = 4u;

    return (rid == BOOT_RID_ERASE_MEMORY) ? Boot_RoutineErase(op, msg) : Boot_RoutineCheck(op, msg, nrc);
}

/* ------------------------------------------------ 0x34 RequestDownload */
Std_ReturnType Boot_SvcRequestDownload(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint32 addr, size;
    (void)op;

    if (msg->reqDataLen != 10u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    if ((msg->reqData[0] != 0x00u) || (msg->reqData[1] != 0x44u)) { *nrc = DCM_E_REQUESTOUTOFRANGE; return E_NOT_OK; }
    addr = Lib_GetU32BE(&msg->reqData[2]);
    size = Lib_GetU32BE(&msg->reqData[6]);

    if ((addr != OTA_DL_START_ADDR) || (size <= APP_HEADER_SIZE) || (size > OTA_DL_MAX_SIZE)) {
        *nrc = DCM_E_REQUESTOUTOFRANGE;
        return E_NOT_OK;
    }
    if ((boot.erased == FALSE) || (boot.dlActive == TRUE)) {
        *nrc = DCM_E_UPLOADDOWNLOADNOTACCEPTED;
        return E_NOT_OK;
    }

    Lib_MemSet(boot_hdrBuf, 0xFFu, sizeof(boot_hdrBuf));
    boot.dlActive   = TRUE;
    boot.dlComplete = FALSE;
    boot.dlSize     = size;
    boot.dlOffset   = 0u;
    boot.nextBsc    = 1u;
    boot.lastBsc    = 0u;
    boot.anyBlock   = FALSE;
    boot.erased     = FALSE;   /* next download needs a new erase */

    msg->resData[0] = 0x20u;   /* lengthFormatIdentifier: 2 bytes maxNumberOfBlockLength */
    Lib_PutU16BE(&msg->resData[1], (uint16)BOOT_MAX_BLOCK_LENGTH);
    msg->resDataLen = 3u;
    return E_OK;
}

/* ---------------------------------------------------- 0x36 TransferData */
Std_ReturnType Boot_SvcTransferData(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint8  bsc;
    uint32 n, off, rem;
    const uint8 *p;
    (void)op;

    if (boot.dlActive == FALSE) { *nrc = DCM_E_REQUESTSEQUENCEERROR; return E_NOT_OK; }
    if ((msg->reqDataLen < 2u) || (msg->reqDataLen > (BOOT_MAX_BLOCK_DATA + 1u))) {
        *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;
        return E_NOT_OK;
    }
    bsc = msg->reqData[0];
    n   = (uint32)msg->reqDataLen - 1u;
    msg->resData[0] = bsc;
    msg->resDataLen = 1u;

    /* Repeated block (lost positive response): acknowledge without writing */
    if ((boot.anyBlock == TRUE) && (bsc == boot.lastBsc)) { return E_OK; }
    if (bsc != boot.nextBsc) { *nrc = DCM_E_WRONGBLOCKSEQUENCECOUNTER; return E_NOT_OK; }

    if (n > (boot.dlSize - boot.dlOffset)) { *nrc = DCM_E_TRANSFERDATASUSPENDED; return E_NOT_OK; }
    if (((n & 1u) != 0u) && ((boot.dlOffset + n) != boot.dlSize)) {
        *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;   /* odd length only for the last block */
        return E_NOT_OK;
    }

    off = boot.dlOffset;
    p   = &msg->reqData[1];
    rem = n;
    if (off < APP_HEADER_SIZE) {                              /* header page -> RAM */
        uint32 k = APP_HEADER_SIZE - off;
        if (k > rem) { k = rem; }
        Lib_MemCopy(&boot_hdrBuf[off], p, k);
        off += k; p += k; rem -= k;
    }
    if (rem > 0u) {                                           /* App Code -> flash */
        if (Fls_Write(APP_START_ADDR + (off - APP_HEADER_SIZE), p, rem) != E_OK) {
            boot.dlActive = FALSE;
            *nrc = DCM_E_GENERALPROGRAMMINGFAILURE;
            return E_NOT_OK;
        }
    }
    boot.dlOffset += n;
    boot.lastBsc   = bsc;
    boot.nextBsc   = (uint8)(bsc + 1u);    /* 0xFF -> 0x00 wrap */
    boot.anyBlock  = TRUE;
    return E_OK;
}

/* ---------------------------------------------- 0x37 RequestTransferExit */
Std_ReturnType Boot_SvcRequestTransferExit(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    (void)op;
    if (msg->reqDataLen != 0u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    if ((boot.dlActive == FALSE) || (boot.dlOffset != boot.dlSize)) {
        *nrc = DCM_E_REQUESTSEQUENCEERROR;
        return E_NOT_OK;
    }
    boot.dlActive   = FALSE;
    boot.dlComplete = TRUE;
    msg->resDataLen = 0u;
    return E_OK;
}

/* ------------------------------------------------------------- DIDs */
Std_ReturnType Boot_ReadDid_F180(uint8 *out)
{
    out[0] = BOOT_SW_VERSION_MAJOR;
    out[1] = BOOT_SW_VERSION_MINOR;
    out[2] = BOOT_SW_VERSION_PATCH;
    return E_OK;
}

Std_ReturnType Boot_ReadDid_F186(uint8 *out)
{
    out[0] = Dcm_GetActiveSession();
    return E_OK;
}

Std_ReturnType Boot_ReadDid_F189(uint8 *out)
{
    (void)BootIf_ReadAppVersion(out);
    return E_OK;
}

Std_ReturnType Boot_ReadDid_F1A0(uint8 *out)
{
    out[0] = (uint8)ECU_ID;
    out[1] = 1u;                       /* running the Bootloader */
    return E_OK;
}
