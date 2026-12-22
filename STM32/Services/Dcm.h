/**
 * @file    Dcm.h
 * @brief   Diagnostic Communication Manager (AUTOSAR Dcm, simplified:
 *          DSL session/S3/P2 handling + DSD dispatch + core DSP services).
 *
 *  Core services (Dcm.c):              0x10, 0x11, 0x3E, 0x22
 *  Bootloader (Bootloader/Boot_Dcm.c): 0x31, 0x34, 0x36, 0x37
 *  Application (Services/Dcm_Dtc.c):   0x19, 0x14
 *  Services / DIDs / sessions per image: Config/Dcm_Cfg_App.c, Config/Dcm_Cfg_Boot.c
 */
#ifndef DCM_H
#define DCM_H

#include "ComStack_Types.h"

#define DCM_E_PENDING           ((Std_ReturnType)10u)

#define DCM_DEFAULT_SESSION     0x01u
#define DCM_PROGRAMMING_SESSION 0x02u
#define DCM_EXTENDED_SESSION    0x03u

#define DCM_SES_MASK(s)         ((uint8)(1u << ((s) - 1u)))
#define DCM_SES_ALL             0x07u
#define DCM_SES_DEF_EXT         (DCM_SES_MASK(DCM_DEFAULT_SESSION) | DCM_SES_MASK(DCM_EXTENDED_SESSION))
#define DCM_SES_PROG            DCM_SES_MASK(DCM_PROGRAMMING_SESSION)

#define DCM_P2_SERVER_MS        50u
#define DCM_P2STAR_SERVER_MS    5000u
#define DCM_S3_SERVER_MS        5000u
#define DCM_BUF_SIZE            264u

/* NRC (ISO 14229-1) */
#define DCM_E_GENERALREJECT                         0x10u
#define DCM_E_SERVICENOTSUPPORTED                   0x11u
#define DCM_E_SUBFUNCTIONNOTSUPPORTED               0x12u
#define DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT 0x13u
#define DCM_E_RESPONSETOOLONG                       0x14u
#define DCM_E_CONDITIONSNOTCORRECT                  0x22u
#define DCM_E_REQUESTSEQUENCEERROR                  0x24u
#define DCM_E_REQUESTOUTOFRANGE                     0x31u
#define DCM_E_UPLOADDOWNLOADNOTACCEPTED             0x70u
#define DCM_E_TRANSFERDATASUSPENDED                 0x71u
#define DCM_E_GENERALPROGRAMMINGFAILURE             0x72u
#define DCM_E_WRONGBLOCKSEQUENCECOUNTER             0x73u
#define DCM_E_RESPONSEPENDING                       0x78u
#define DCM_E_SUBFUNCTIONNOTSUPPORTEDINACTIVESESSION 0x7Eu
#define DCM_E_SERVICENOTSUPPORTEDINACTIVESESSION    0x7Fu

typedef uint8 Dcm_NegativeResponseCodeType;
typedef enum { DCM_INITIAL = 0, DCM_PENDING } Dcm_OpStatusType;

typedef struct {
    const uint8 *reqData;       /* bytes after SID (sub-function SPRMIB bit cleared) */
    uint16       reqDataLen;
    uint8       *resData;       /* bytes after positive response SID                 */
    uint16       resDataLen;
    uint16       resMaxDataLen;
    boolean      isFunctional;
} Dcm_MsgContextType;

typedef Std_ReturnType (*Dcm_ServiceFncType)(Dcm_OpStatusType op, Dcm_MsgContextType *msg,
                                             Dcm_NegativeResponseCodeType *nrc);
typedef struct {
    uint8              sid;
    uint8              sessionMask;
    boolean            hasSubFunction;
    Dcm_ServiceFncType fnc;
} Dcm_ServiceCfgType;

typedef Std_ReturnType (*Dcm_DidReadFncType)(uint8 *out);
typedef struct {
    uint16             did;
    uint8              len;
    Dcm_DidReadFncType read;
} Dcm_DidCfgType;

/* Configuration (Config/Dcm_Cfg_*.c) */
extern const Dcm_ServiceCfgType Dcm_ServiceCfg[];
extern const uint8              Dcm_NumServices;
extern const Dcm_DidCfgType     Dcm_DidCfg[];
extern const uint8              Dcm_NumDids;

/* PduR interface IDs */
#define DCM_RX_PHYS             0u
#define DCM_RX_FUNC             1u
#define DCM_TX_DIAG             0u

/* API */
void    Dcm_Init(uint8 startSession);
void    Dcm_MainFunction(void);                                          /* 1..10 ms */
void    Dcm_RxIndication(PduIdType rxPduId, const PduInfoType *info);     /* from PduR */
void    Dcm_TxConfirmation(PduIdType txPduId, Std_ReturnType result);    /* from PduR */
uint8   Dcm_GetActiveSession(void);
void    Dcm_RequestResetAfterResponse(void);

/* Core service handlers (referenced by Dcm_Cfg_*.c) */
Std_ReturnType Dcm_SvcSessionControl(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Dcm_SvcEcuReset(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Dcm_SvcTesterPresent(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Dcm_SvcReadDid(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);

/* Callouts implemented by the image (App: App/App_Dcm.c, Boot: Bootloader/Boot_Dcm.c) */
Std_ReturnType DcmCallout_SessionChange(uint8 oldSes, uint8 newSes, Dcm_NegativeResponseCodeType *nrc);
void           DcmCallout_S3Timeout(uint8 oldSes);
void           DcmCallout_PerformReset(void);

#endif /* DCM_H */
