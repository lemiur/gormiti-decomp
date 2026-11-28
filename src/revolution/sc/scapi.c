// Reference: SHSM src/revolution/sc/scapi.c
// Reference: zeldaret/tp libs/revolution/src/sc/scapi.c
// Reference: doldecomp/ogws src/revolution/SC/scapi.c
// Reference: freeqaz/rb3 src/sdk/RVL_SDK/src/sc/scapi.c (SCGetSimpleAddressRegionIdHi and SCGetSimpleAddressID)
//
// Retail keeps only the accessors the game links: the setters of the reference (SCSetEuRgb60Mode, SCSetProgressiveMode)
// are absent. SCGet/SetBtDeviceInfoArray and SCGet/SetBtCmpDevInfoArray are not in tp and SCGetBtDpdSensibility and the
// Wii Remote setting accessors are empty stubs there; their names and signatures follow ogws and this link's map.
// SCGetSimpleAddressRegionIdHi is not in tp, ogws or SHSM; it is reconstructed from the target, its checks agreeing
// with rb3 (the shared check is the inline helper SCGetSimpleAddress, an invented name).
#include <revolution/os.h>
#include <revolution/sc.h>

#include <string.h>

/*
 * SCGetAspectRatio
 *
 * Reads the aspect-ratio setting (1 is 16:9, anything else 4:3).
 */
// 0x803C7C40
u8 SCGetAspectRatio(void) {
    u8 aspect;

    if (!SCFindU8Item(&aspect, SC_ITEM_ID_IPL_ASPECT_RATIO)) {
        aspect = 0;
    } else {
        if (aspect != 1) {
            aspect = 0;
        }
    }

    return aspect;
}

/*
 * SCGetDisplayOffsetH
 *
 * Reads the horizontal display offset, clamped to +-32 and made even.
 */
// 0x803C7CA0
s8 SCGetDisplayOffsetH(void) {
    s8 offset;

    if (!SCFindS8Item(&offset, SC_ITEM_ID_IPL_DISPLAY_OFFSET_H)) {
        offset = 0;
    } else {
        if (offset < -32) {
            offset = -32;
        } else if (offset > 32) {
            offset = 32;
        }
    }

    offset &= ~1;
    return offset;
}

/*
 * SCGetEuRgb60Mode
 *
 * Reads the EURGB60 (60 Hz PAL) setting (1 is on, anything else off).
 */
// 0x803C7D20
u8 SCGetEuRgb60Mode(void) {
    u8 mode;

    if (!SCFindU8Item(&mode, SC_ITEM_ID_IPL_EURGB60_MODE)) {
        mode = 0;
    } else {
        if (mode != 1) {
            mode = 0;
        }
    }

    return mode;
}

/*
 * SCGetIdleMode
 *
 * Reads the idle-mode setting (WiiConnect24 standby, slot light).
 */
// 0x803C7D80
BOOL SCGetIdleMode(SCIdleModeInfo* info) {
    return SCFindByteArrayItem(info, sizeof(*info), SC_ITEM_ID_IPL_IDLE_MODE);
}

/*
 * SCGetLanguage
 *
 * Reads the system language; when the item is missing the product area picks Japanese or English,
 * and an out-of-range value reads as English.
 */
// 0x803C7D90
u8 SCGetLanguage(void) {
    u8 lang;
    s8 area;

    if (!SCFindU8Item(&lang, SC_ITEM_ID_IPL_LANGUAGE)) {
        area = SCGetProductArea();

        if (area == 0) {
            lang = SC_LANG_JAPANESE;
        } else {
            lang = SC_LANG_ENGLISH;
        }
    } else {
        if (lang > SC_LANG_KOREAN) {
            lang = SC_LANG_ENGLISH;
        }
    }

    return lang;
}

/*
 * SCGetProgressiveMode
 *
 * Reads the progressive-scan setting (1 is on, anything else off).
 */
// 0x803C7E00
u8 SCGetProgressiveMode(void) {
    u8 mode;

    if (!SCFindU8Item(&mode, SC_ITEM_ID_IPL_PROGRESSIVE_MODE)) {
        mode = 0;
    } else {
        if (mode != 1) {
            mode = 0;
        }
    }

    return mode;
}

/*
 * SCGetScreenSaverMode
 *
 * Reads the screen-saver flag (on when missing).
 */
// 0x803C7E60
u8 SCGetScreenSaverMode(void) {
    u8 mode;

    if (!SCFindU8Item(&mode, SC_ITEM_ID_IPL_SCREEN_SAVER_MODE)) {
        mode = 1;
    } else {
        if (mode != 1) {
            mode = 0;
        }
    }

    return mode;
}

/*
 * SCGetSoundMode
 *
 * Reads the sound mode (0 mono, 1 stereo, 2 surround); stereo when missing or out of range.
 */
// 0x803C7EC0
u8 SCGetSoundMode(void) {
    u8 mode;

    if (!SCFindU8Item(&mode, SC_ITEM_ID_IPL_SOUND_MODE)) {
        mode = 1;
    } else {
        if (mode != 0 && mode != 1 && mode != 2) {
            mode = 1;
        }
    }

    return mode;
}

/*
 * SCGetCounterBias
 *
 * Reads the real-time-clock counter bias in seconds (189388800 when missing).
 */
// 0x803C7F20
u32 SCGetCounterBias(void) {
    u32 bias;

    if (!SCFindU32Item(&bias, SC_ITEM_ID_IPL_COUNTER_BIAS)) {
        bias = 189388800;
    }

    return bias;
}

/*
 * SCGetBtDeviceInfoArray
 *
 * Reads the table of paired Bluetooth devices.
 */
// 0x803C7F60
void SCGetBtDeviceInfoArray(SCBtDeviceInfoArray* array) {
    SCFindByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_DEVICE_INFO);
}

/*
 * SCSetBtDeviceInfoArray
 *
 * Replaces the table of paired Bluetooth devices.
 */
// 0x803C7F70
BOOL SCSetBtDeviceInfoArray(const SCBtDeviceInfoArray* array) {
    return SCReplaceByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_DEVICE_INFO);
}

/*
 * SCGetBtCmpDevInfoArray
 *
 * Reads the table of companion Bluetooth devices.
 */
// 0x803C7F80
void SCGetBtCmpDevInfoArray(SCBtCmpDevInfoArray* array) {
    SCFindByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_CMPDEV_INFO);
}

/*
 * SCSetBtCmpDevInfoArray
 *
 * Replaces the table of companion Bluetooth devices.
 */
// 0x803C7F90
BOOL SCSetBtCmpDevInfoArray(const SCBtCmpDevInfoArray* array) {
    return SCReplaceByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_CMPDEV_INFO);
}

/*
 * SCGetBtDpdSensibility
 *
 * Reads the pointer sensitivity, clamped to 1..5 (2 when missing).
 */
// 0x803C7FA0
u32 SCGetBtDpdSensibility(void) {
    u32 sensibility;

    if (!SCFindU32Item(&sensibility, SC_ITEM_ID_BT_DPD_SENSIBILITY)) {
        sensibility = 2;
    } else {
        if (sensibility < 1) {
            sensibility = 1;
        } else if (sensibility > 5) {
            sensibility = 5;
        }
    }

    return sensibility;
}

/*
 * SCGetWpadMotorMode
 *
 * Reads the remote rumble flag (on when missing).
 */
// 0x803C8010
u8 SCGetWpadMotorMode(void) {
    u8 mode;

    if (!SCFindU8Item(&mode, SC_ITEM_ID_BT_MOTOR_MODE)) {
        mode = 1;
    } else {
        if (mode != 1) {
            mode = 0;
        }
    }

    return mode;
}

/*
 * SCSetWpadMotorMode
 *
 * Stores the remote rumble flag.
 */
// 0x803C8070
BOOL SCSetWpadMotorMode(u8 mode) {
    return SCReplaceU8Item(mode, SC_ITEM_ID_BT_MOTOR_MODE);
}

/*
 * SCGetWpadSensorBarPosition
 *
 * Reads the sensor bar position (0 below the screen, 1 above).
 */
// 0x803C8080
u8 SCGetWpadSensorBarPosition(void) {
    u8 position;

    if (!SCFindU8Item(&position, SC_ITEM_ID_BT_SENSOR_BAR_POSITION)) {
        position = 0;
    } else {
        if (position != 1) {
            position = 0;
        }
    }

    return position;
}

/*
 * SCGetWpadSpeakerVolume
 *
 * Reads the remote speaker volume, at most 127 (89 when missing).
 */
// 0x803C80E0
u8 SCGetWpadSpeakerVolume(void) {
    u8 volume;

    if (!SCFindU8Item(&volume, SC_ITEM_ID_BT_SPEAKER_VOLUME)) {
        volume = 89;
    } else {
        if (volume > 127) {
            volume = 127;
        }
    }

    return volume;
}

/*
 * SCSetWpadSpeakerVolume
 *
 * Stores the remote speaker volume.
 */
// 0x803C8140
BOOL SCSetWpadSpeakerVolume(u8 volume) {
    return SCReplaceU8Item(volume, SC_ITEM_ID_BT_SPEAKER_VOLUME);
}

/*
 * SCSimpleAddress (invented name; layout from the target)
 *
 * The IPL.SADR item: its first word is the address id, whose high byte is the region id; the rest is the address
 * data.
 */
typedef struct SCSimpleAddress {
    u32 id;
    u8 data[0x1004];
} SCSimpleAddress;

static SCSimpleAddress TempSimpleAddress;

/*
 * SCGetSimpleAddress (invented name; inlined, no retail copy)
 *
 * Reads the simple address item into TempSimpleAddress; fails when the item is missing or its id is unset (all
 * ones, or an all-ones byte). An id without a sub-region byte clears the address data, keeping the id. The target
 * shows the helper's boundary: its TRUE/FALSE result is materialised and tested again, and the caller reloads
 * TempSimpleAddress from a fresh base. rb3's scapi.c reconstructs the same check in SCGetSimpleAddressID, so the
 * SDK's simple address accessors share it.
 */
static BOOL SCGetSimpleAddress(void) {
    u32 id;
    BOOL enabled;

    if (SCFindByteArrayItem(&TempSimpleAddress, sizeof(TempSimpleAddress), SC_ITEM_ID_IPL_SIMPLE_ADDRESS) &&
        TempSimpleAddress.id != 0xFFFFFFFF && (TempSimpleAddress.id & 0xFF000000) != 0 &&
        (TempSimpleAddress.id & 0xFF000000) != 0xFF000000 && (TempSimpleAddress.id & 0x00FF0000) != 0x00FF0000)
    {
        enabled = OSDisableInterrupts();
        id = TempSimpleAddress.id;

        if ((id & 0x00FF0000) == 0) {
            memset(&TempSimpleAddress, 0, sizeof(TempSimpleAddress));
            TempSimpleAddress.id = id;
        }

        OSRestoreInterrupts(enabled);
        return TRUE;
    }

    return FALSE;
}

/*
 * SCGetSimpleAddressRegionIdHi
 *
 * Returns the high byte of the simple address id (the region id) through regionIdHi.
 */
// 0x803C8150
BOOL SCGetSimpleAddressRegionIdHi(u8* regionIdHi) {
    if (SCGetSimpleAddress()) {
        *regionIdHi = TempSimpleAddress.id >> 24;
        return TRUE;
    }

    return FALSE;
}
