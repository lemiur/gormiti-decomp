// Reference: zeldaret/tp libs/dolphin/src/sp/sp.c (the SDK's SP sound-table library, GameCube text)
// The debug-only ASSERTLINE checks compile to nothing in this release build and are left out.
// The sync flags are the Wii AX ones (tp has the GameCube bit values), from the bytes of SPPrepareSound.
#include <revolution/sp.h>
#include <revolution/os.h>

void SPInitSoundTable(SPSoundTable* table, u32 aramBase, u32 zeroBase) {
    int i;
    SPSoundEntry* sound;
    SPADPCM* adpcm;
    u32 aramBase4, aramBase8, aramBase16;
    u32 zeroBase4, zeroBase8, zeroBase16;

    aramBase4 = aramBase << 1;
    zeroBase4 = (zeroBase << 1) + 2;
    aramBase8 = aramBase;

    zeroBase8 = zeroBase;
    aramBase16 = aramBase >> 1;
    zeroBase16 = zeroBase >> 1;

    sound = &table->sound[0];
    adpcm = (SPADPCM*)&table->sound[table->entries];

    for (i = 0; i < table->entries; i++) {
        switch (sound->type) {
        case 0:
            sound->loopAddr = zeroBase4;
            sound->loopEndAddr = 0;
            sound->endAddr = aramBase4 + sound->endAddr;
            sound->currentAddr = aramBase4 + sound->currentAddr;
            sound->adpcm = adpcm;
            adpcm++;
            break;
        case 1:
            sound->loopAddr = aramBase4 + sound->loopAddr;
            sound->loopEndAddr = aramBase4 + sound->loopEndAddr;
            sound->endAddr = aramBase4 + sound->endAddr;
            sound->currentAddr = aramBase4 + sound->currentAddr;
            sound->adpcm = adpcm;
            adpcm++;
            break;
        case 2:
            sound->loopAddr = zeroBase16;
            sound->loopEndAddr = 0;
            sound->endAddr = aramBase16 + sound->endAddr;
            sound->currentAddr = aramBase16 + sound->currentAddr;
            break;
        case 3:
            sound->loopAddr = aramBase16 + sound->loopAddr;
            sound->loopEndAddr = aramBase16 + sound->loopEndAddr;
            sound->endAddr = aramBase16 + sound->endAddr;
            sound->currentAddr = aramBase16 + sound->currentAddr;
            break;
        case 4:
            sound->loopAddr = zeroBase8;
            sound->loopEndAddr = 0;
            sound->endAddr = aramBase8 + sound->endAddr;
            sound->currentAddr = aramBase8 + sound->currentAddr;
            break;
        case 5:
            sound->loopAddr = aramBase8 + sound->loopAddr;
            sound->loopEndAddr = aramBase8 + sound->loopEndAddr;
            sound->endAddr = aramBase8 + sound->endAddr;
            sound->currentAddr = aramBase8 + sound->currentAddr;
            break;
        }
        sound++;
    }
} // no copy in retail

// 0x803AE280
SPSoundEntry* SPGetSoundEntry(SPSoundTable* table, u32 index) {

    if (table->entries > index) {
        return &table->sound[index];
    }

    return NULL;
}

// 0x803AE2B0
void SPPrepareSound(SPSoundEntry* sound, AXVPB* axvpb, u32 sampleRate) {
    BOOL old;
    u32 srcBits;
    u32 loopAddr, endAddr, currentAddr;
    u16* p;
    u16* p1;

    srcBits = 0x10000 * ((f32)sampleRate / 32000);

    switch (sound->type) {
    case 0:
        loopAddr = sound->loopAddr;
        endAddr = sound->endAddr;
        currentAddr = sound->currentAddr;

        p = (u16*)&axvpb->pb.addr;
        p1 = (u16*)sound->adpcm;

        old = OSDisableInterrupts();

        *p++ = 0;
        *p++ = 0;
        *p++ = (u16)(loopAddr >> 0x10);
        *p++ = (u16)(loopAddr & 0xFFFF);
        *p++ = (u16)(endAddr >> 0x10);
        *p++ = (u16)(endAddr & 0xFFFF);
        *p++ = (u16)(currentAddr >> 0x10);
        *p++ = (u16)(currentAddr & 0xFFFF);
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = (u16)(srcBits >> 0x10);
        *p++ = (u16)(srcBits & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;

        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_SRC;
        OSRestoreInterrupts(old);
        break;
    case 1:
        loopAddr = sound->loopAddr;
        endAddr = sound->loopEndAddr;
        currentAddr = sound->currentAddr;

        p = (u16*)&axvpb->pb.addr;
        p1 = (u16*)sound->adpcm;

        old = OSDisableInterrupts();

        *p++ = 1;
        *p++ = 0;
        *p++ = (u16)(loopAddr >> 0x10);
        *p++ = (u16)(loopAddr & 0xFFFF);
        *p++ = (u16)(endAddr >> 0x10);
        *p++ = (u16)(endAddr & 0xFFFF);
        *p++ = (u16)(currentAddr >> 0x10);
        *p++ = (u16)(currentAddr & 0xFFFF);
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = (u16)(srcBits >> 0x10);
        *p++ = (u16)(srcBits & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = *p1++;
        *p++ = *p1++;
        *p++ = *p1++;

        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_SRC | AX_PBSYNC_ADPCM_LOOP;
        OSRestoreInterrupts(old);
        break;
    case 2:
        loopAddr = sound->loopAddr;
        endAddr = sound->endAddr;
        currentAddr = sound->currentAddr;

        p = (u16*)&axvpb->pb.addr;

        old = OSDisableInterrupts();

        *p++ = 0;
        *p++ = 10;
        *p++ = (u16)(loopAddr >> 0x10);
        *p++ = (u16)(loopAddr & 0xFFFF);
        *p++ = (u16)(endAddr >> 0x10);
        *p++ = (u16)(endAddr & 0xFFFF);
        *p++ = (u16)(currentAddr >> 0x10);
        *p++ = (u16)(currentAddr & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x800;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = (u16)(srcBits >> 0x10);
        *p++ = (u16)(srcBits & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;

        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_SRC;
        OSRestoreInterrupts(old);
        break;
    case 3:
        loopAddr = sound->loopAddr;
        endAddr = sound->loopEndAddr;
        currentAddr = sound->currentAddr;

        p = (u16*)&axvpb->pb.addr;

        old = OSDisableInterrupts();

        *p++ = 1;
        *p++ = 10;
        *p++ = (u16)(loopAddr >> 0x10);
        *p++ = (u16)(loopAddr & 0xFFFF);
        *p++ = (u16)(endAddr >> 0x10);
        *p++ = (u16)(endAddr & 0xFFFF);
        *p++ = (u16)(currentAddr >> 0x10);
        *p++ = (u16)(currentAddr & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x800;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = (u16)(srcBits >> 0x10);
        *p++ = (u16)(srcBits & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;

        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_SRC;
        OSRestoreInterrupts(old);
        break;
    case 4:
        loopAddr = sound->loopAddr;
        endAddr = sound->endAddr;
        currentAddr = sound->currentAddr;

        p = (u16*)&axvpb->pb.addr;

        old = OSDisableInterrupts();

        *p++ = 0;
        *p++ = 0x19;
        *p++ = (u16)(loopAddr >> 0x10);
        *p++ = (u16)(loopAddr & 0xFFFF);
        *p++ = (u16)(endAddr >> 0x10);
        *p++ = (u16)(endAddr & 0xFFFF);
        *p++ = (u16)(currentAddr >> 0x10);
        *p++ = (u16)(currentAddr & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x100;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = (u16)(srcBits >> 0x10);
        *p++ = (u16)(srcBits & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;

        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_SRC;
        OSRestoreInterrupts(old);
        break;
    case 5:
        loopAddr = sound->loopAddr;
        endAddr = sound->loopEndAddr;
        currentAddr = sound->currentAddr;

        p = (u16*)&axvpb->pb.addr;

        old = OSDisableInterrupts();

        *p++ = 1;
        *p++ = 0x19;
        *p++ = (u16)(loopAddr >> 0x10);
        *p++ = (u16)(loopAddr & 0xFFFF);
        *p++ = (u16)(endAddr >> 0x10);
        *p++ = (u16)(endAddr & 0xFFFF);
        *p++ = (u16)(currentAddr >> 0x10);
        *p++ = (u16)(currentAddr & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x100;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = (u16)(srcBits >> 0x10);
        *p++ = (u16)(srcBits & 0xFFFF);
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;

        axvpb->sync |= AX_PBSYNC_ADDR | AX_PBSYNC_ADPCM | AX_PBSYNC_SRC;
        OSRestoreInterrupts(old);
        break;
    }
}

void SPPrepareEnd(SPSoundEntry* sound, AXVPB* axvpb) {
    BOOL old;

    old = OSDisableInterrupts();

    axvpb->pb.addr.loopFlag = 0;
    axvpb->pb.addr.endAddressHi = sound->endAddr >> 0x10;
    axvpb->pb.addr.endAddressLo = sound->endAddr & 0xFFFF;

    axvpb->sync |= AX_PBSYNC_LOOP_FLAG | AX_PBSYNC_END_ADDR;
    OSRestoreInterrupts(old);
} // no copy in retail
