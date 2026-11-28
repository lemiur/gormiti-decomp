#ifndef TRK_NUBINIT_H
#define TRK_NUBINIT_H

#include <revolution/types.h>
#include "TRK/dserror.h"

#ifdef __cplusplus
extern "C" {
#endif

DSError TRK_InitializeNub(void);
DSError TRK_TerminateNub(void);
void TRK_NubWelcome(void);
BOOL TRK_InitializeEndian(void);

extern BOOL gTRKBigEndian;

#ifdef __cplusplus
}
#endif

#endif /* TRK_NUBINIT_H */
