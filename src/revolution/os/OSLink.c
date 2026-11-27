// Reference: SHSM src/revolution/os/OSLink.c
#include <revolution/os.h>

/*
 * __OSModuleInit
 *
 * Empties the list of loaded modules at boot.
 */
// 0x80399B90
void __OSModuleInit(void) {
    __OSModuleInfoList.head = __OSModuleInfoList.tail = NULL;
    __OSStringTable = NULL;
}
