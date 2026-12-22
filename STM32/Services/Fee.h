/**
 * @file    Fee.h
 * @brief   Flash EEPROM Emulation (AUTOSAR Fee, simplified: synchronous API,
 *          fixed block size, used through MemIf by NvM).
 *
 *  DTC area 0x0800F800 (2 KB) = 2 pages used alternately.
 *  Page   : [Header 16 B][Record 0]...[Record 30]          (31 x 32 B)
 *  Header : seq(4) ~seq(4) reserved(4) magic(4)  - magic written LAST
 *  Record : blockNumber(2) ~blockNumber(2) data(24) crc32(4)
 *  Write  = append a new record; read = latest valid record of the block.
 *  Page full -> latest record of EVERY block copied to the other page (swap).
 *  A record torn by power loss fails its CRC and is ignored; a swap torn by
 *  power loss has no magic yet, so the old page stays active.
 */
#ifndef FEE_H
#define FEE_H

#include "Std_Types.h"

#define FEE_BLOCK_SIZE       24u      /* user data per block                 */
#define FEE_RECORD_SIZE      32u
#define FEE_HEADER_SIZE      16u
#define FEE_RECS_PER_PAGE    31u
#define FEE_MAX_BLOCK_NUMBER 0xFFFEu

void           Fee_Init(void);
Std_ReturnType Fee_Read(uint16 blockNumber, uint8 *dst);          /* E_NOT_OK: never written  */
Std_ReturnType Fee_Write(uint16 blockNumber, const uint8 *src);   /* FEE_BLOCK_SIZE bytes     */
Std_ReturnType Fee_Format(void);                                  /* [project-specific] erase */

/* diagnostics / tests */
uint8          Fee_GetActivePage(void);    /* 0, 1, 0xFF = no valid page */
uint32         Fee_GetSequence(void);
uint8          Fee_GetUsedSlots(void);

#endif /* FEE_H */
