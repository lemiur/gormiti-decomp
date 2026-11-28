// Reference: SHSM src/MetroTRK/Portable/main_TRK.c

#include "TRK/dserror.h"
#include "TRK/main_TRK.h"
#include "TRK/mainloop.h"
#include "TRK/nubinit.h"

static DSError TRK_mainError;

/* Entry point of the MetroTRK nub: brings it up, runs the main loop and tears it down. */
// 0x802B14CC
DSError TRK_main(void) {
    TRK_mainError = TRK_InitializeNub();

    if (TRK_mainError == DS_NoError) {
        TRK_NubWelcome();
        TRK_NubMainLoop();
    }

    TRK_mainError = TRK_TerminateNub();
    return TRK_mainError;
}
