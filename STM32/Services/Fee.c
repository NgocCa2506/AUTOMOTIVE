/**
 * @file    Fee.c
 */
#include "Fee.h"
#include "Fls.h"
#include "Crc.h"
#include "Flash_Layout.h"
#include "Lib.h"

#define FEE_PAGE_MAGIC      0x50454546u   /* "FEEP" */
#define FEE_PAGE_ADDR(p)    (DTC_START_ADDR + ((uint32)(p) * FLASH_PAGE_SIZE))
#define FEE_REC_ADDR(p, i)  (FEE_PAGE_ADDR(p) + FEE_HEADER_SIZE + ((uint32)(i) * FEE_RECORD_SIZE))
#define FEE_NO_PAGE         0xFFu

typedef struct {
    uint16 blockNumber;
    uint16 blockNumberInv;
    uint8  data[FEE_BLOCK_SIZE];
    uint32 crc;
} Fee_RecordType;

typedef struct {
    uint32 seq;
    uint32 seqInv;
    uint32 reserved;
    uint32 magic;
} Fee_PageHdrType;

typedef char Fee_RecSizeCheck[(sizeof(Fee_RecordType) == FEE_RECORD_SIZE) ? 1 : -1];
typedef char Fee_PageCheck[((FEE_HEADER_SIZE + (FEE_RECS_PER_PAGE * FEE_RECORD_SIZE)) <= FLASH_PAGE_SIZE) ? 1 : -1];

static uint8  fee_active = FEE_NO_PAGE;
static uint32 fee_seq;
static uint8  fee_nextSlot;

/* ---------------------------------------------------------- helpers */
static boolean Fee_PageValid(uint8 p, uint32 *seq)
{
    Fee_PageHdrType h;
    (void)Fls_Read(FEE_PAGE_ADDR(p), (uint8 *)&h, sizeof(h));
    if ((h.magic == FEE_PAGE_MAGIC) && (h.seq == ~h.seqInv)) { *seq = h.seq; return TRUE; }
    return FALSE;
}

static boolean Fee_RecValid(const Fee_RecordType *r)
{
    return ((r->blockNumber == (uint16)~r->blockNumberInv) &&
            (Crc_CalculateCRC32((const uint8 *)r, FEE_RECORD_SIZE - 4u, 0u, TRUE) == r->crc)) ? TRUE : FALSE;
}

static Std_ReturnType Fee_WriteHeader(uint8 p, uint32 seq)
{
    Fee_PageHdrType h;
    h.seq = seq; h.seqInv = ~seq; h.reserved = 0xFFFFFFFFu; h.magic = FEE_PAGE_MAGIC;
    if (Fls_Write(FEE_PAGE_ADDR(p), (const uint8 *)&h, 12u) != E_OK) { return E_NOT_OK; }
    return Fls_Write(FEE_PAGE_ADDR(p) + 12u, (const uint8 *)&h.magic, 4u);   /* magic last */
}

static Std_ReturnType Fee_ErasePage(uint8 p)
{
    if (Fls_IsBlank(FEE_PAGE_ADDR(p), FLASH_PAGE_SIZE) == TRUE) { return E_OK; }
    return Fls_Erase(FEE_PAGE_ADDR(p), FLASH_PAGE_SIZE);
}

static uint8 Fee_FindFreeSlot(uint8 p)
{
    uint8 i;
    for (i = 0u; i < FEE_RECS_PER_PAGE; i++) {
        if (Fls_IsBlank(FEE_REC_ADDR(p, i), FEE_RECORD_SIZE) == TRUE) { return i; }   /* append only */
    }
    return (uint8)FEE_RECS_PER_PAGE;
}

static boolean Fee_FindLatest(uint8 p, uint8 limit, uint16 blk, Fee_RecordType *out)
{
    Fee_RecordType r;
    boolean found = FALSE;
    uint8 i;
    for (i = 0u; i < limit; i++) {
        (void)Fls_Read(FEE_REC_ADDR(p, i), (uint8 *)&r, FEE_RECORD_SIZE);
        if ((r.blockNumber == blk) && (Fee_RecValid(&r) == TRUE)) { *out = r; found = TRUE; }
    }
    return found;
}

/* Copy the latest record of EVERY block to the other page (never lose a block). */
static Std_ReturnType Fee_Swap(void)
{
    uint8 src = fee_active;
    uint8 dst = (uint8)(src ^ 1u);
    uint8 i, j, out = 0u;
    Fee_RecordType r, later;

    if (Fee_ErasePage(dst) != E_OK) { return E_NOT_OK; }
    for (i = 0u; i < fee_nextSlot; i++) {
        boolean newer = FALSE;
        (void)Fls_Read(FEE_REC_ADDR(src, i), (uint8 *)&r, FEE_RECORD_SIZE);
        if (Fee_RecValid(&r) == FALSE) { continue; }
        for (j = (uint8)(i + 1u); j < fee_nextSlot; j++) {
            (void)Fls_Read(FEE_REC_ADDR(src, j), (uint8 *)&later, FEE_RECORD_SIZE);
            if ((later.blockNumber == r.blockNumber) && (Fee_RecValid(&later) == TRUE)) { newer = TRUE; break; }
        }
        if (newer == FALSE) {
            if (Fls_Write(FEE_REC_ADDR(dst, out), (const uint8 *)&r, FEE_RECORD_SIZE) != E_OK) { return E_NOT_OK; }
            out++;
        }
    }
    if (Fee_WriteHeader(dst, fee_seq + 1u) != E_OK) { return E_NOT_OK; }
    fee_active   = dst;
    fee_seq      = fee_seq + 1u;
    fee_nextSlot = out;
    return E_OK;
}

/* ------------------------------------------------------------------ API */
void Fee_Init(void)
{
    uint32 s0 = 0u, s1 = 0u;
    boolean v0 = Fee_PageValid(0u, &s0);
    boolean v1 = Fee_PageValid(1u, &s1);

    if ((v0 == TRUE) && ((v1 == FALSE) || (s0 >= s1))) { fee_active = 0u; fee_seq = s0; }
    else if (v1 == TRUE)                                { fee_active = 1u; fee_seq = s1; }
    else {
        fee_seq = 0u;
        if (Fee_Format() != E_OK) { fee_active = FEE_NO_PAGE; }
    }
    fee_nextSlot = (fee_active != FEE_NO_PAGE) ? Fee_FindFreeSlot(fee_active) : 0u;
}

Std_ReturnType Fee_Read(uint16 blockNumber, uint8 *dst)
{
    Fee_RecordType r;
    if (fee_active == FEE_NO_PAGE) { return E_NOT_OK; }
    if (Fee_FindLatest(fee_active, fee_nextSlot, blockNumber, &r) == FALSE) { return E_NOT_OK; }
    Lib_MemCopy(dst, r.data, FEE_BLOCK_SIZE);
    return E_OK;
}

Std_ReturnType Fee_Write(uint16 blockNumber, const uint8 *src)
{
    Fee_RecordType r;

    if ((fee_active == FEE_NO_PAGE) || (blockNumber > FEE_MAX_BLOCK_NUMBER)) { return E_NOT_OK; }
    r.blockNumber    = blockNumber;
    r.blockNumberInv = (uint16)~blockNumber;
    Lib_MemCopy(r.data, src, FEE_BLOCK_SIZE);
    r.crc = Crc_CalculateCRC32((const uint8 *)&r, FEE_RECORD_SIZE - 4u, 0u, TRUE);

    if (fee_nextSlot >= FEE_RECS_PER_PAGE) {
        if (Fee_Swap() != E_OK) { return E_NOT_OK; }
        if (fee_nextSlot >= FEE_RECS_PER_PAGE) { return E_NOT_OK; }   /* more blocks than slots */
    }
    if (Fls_Write(FEE_REC_ADDR(fee_active, fee_nextSlot), (const uint8 *)&r, FEE_RECORD_SIZE) != E_OK) {
        fee_nextSlot++;            /* damaged slot is skipped */
        return E_NOT_OK;
    }
    fee_nextSlot++;
    return E_OK;
}

Std_ReturnType Fee_Format(void)
{
    uint32 newSeq = fee_seq + 1u;
    if ((Fee_ErasePage(1u) != E_OK) || (Fee_ErasePage(0u) != E_OK) || (Fee_WriteHeader(0u, newSeq) != E_OK)) {
        fee_active = FEE_NO_PAGE;
        return E_NOT_OK;
    }
    fee_active   = 0u;
    fee_seq      = newSeq;
    fee_nextSlot = 0u;
    return E_OK;
}

uint8  Fee_GetActivePage(void) { return fee_active; }
uint32 Fee_GetSequence(void)   { return fee_seq; }
uint8  Fee_GetUsedSlots(void)  { return fee_nextSlot; }
