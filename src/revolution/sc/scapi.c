// Reference: SHSM src/revolution/sc/scapi.c
// Reference: zeldaret/tp libs/revolution/src/sc/scapi.c
// Reference: doldecomp/ogws src/revolution/SC/scapi.c
//
// Retail keeps only the accessors the game links: the setters of the reference (SCSetEuRgb60Mode, SCSetProgressiveMode)
// are absent. SCGet/SetBtDeviceInfoArray and SCGet/SetBtCmpDevInfoArray are not in tp and SCGetBtDpdSensibility and the
// Wii Remote setting accessors are empty stubs there; their names and signatures follow ogws and this link's map.
// SCGetSimpleAddressRegionIdHi has no reference text and is reconstructed from the target.
#include <revolution/os.h>
#include <revolution/sc.h>

#include <string.h>

/*
 * SCGetAspectRatio
 *
 * Reads the aspect-ratio setting (1 is 16:9, anything else 4:3).
 */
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
} // 0x803C7C40

/*
 * SCGetDisplayOffsetH
 *
 * Reads the horizontal display offset, clamped to +-32 and made even.
 */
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
} // 0x803C7CA0

/*
 * SCGetEuRgb60Mode
 *
 * Reads the EURGB60 (60 Hz PAL) setting (1 is on, anything else off).
 */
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
} // 0x803C7D20

/*
 * SCGetIdleMode
 *
 * Reads the idle-mode setting (WiiConnect24 standby, slot light).
 */
BOOL SCGetIdleMode(SCIdleModeInfo* info) {
    return SCFindByteArrayItem(info, sizeof(*info), SC_ITEM_ID_IPL_IDLE_MODE);
} // 0x803C7D80

/*
 * SCGetLanguage
 *
 * Reads the system language; when the item is missing the product area picks Japanese or English,
 * and an out-of-range value reads as English.
 */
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
} // 0x803C7D90

/*
 * SCGetProgressiveMode
 *
 * Reads the progressive-scan setting (1 is on, anything else off).
 */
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
} // 0x803C7E00

/*
 * SCGetScreenSaverMode
 *
 * Reads the screen-saver flag (on when missing).
 */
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
} // 0x803C7E60

/*
 * SCGetSoundMode
 *
 * Reads the sound mode (0 mono, 1 stereo, 2 surround); stereo when missing or out of range.
 */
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
} // 0x803C7EC0

/*
 * SCGetCounterBias
 *
 * Reads the real-time-clock counter bias in seconds (189388800 when missing).
 */
u32 SCGetCounterBias(void) {
    u32 bias;

    if (!SCFindU32Item(&bias, SC_ITEM_ID_IPL_COUNTER_BIAS)) {
        bias = 189388800;
    }

    return bias;
} // 0x803C7F20

/*
 * SCGetBtDeviceInfoArray
 *
 * Reads the table of paired Bluetooth devices.
 */
void SCGetBtDeviceInfoArray(SCBtDeviceInfoArray* array) {
    SCFindByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_DEVICE_INFO);
} // 0x803C7F60

/*
 * SCSetBtDeviceInfoArray
 *
 * Replaces the table of paired Bluetooth devices.
 */
BOOL SCSetBtDeviceInfoArray(const SCBtDeviceInfoArray* array) {
    return SCReplaceByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_DEVICE_INFO);
} // 0x803C7F70

/*
 * SCGetBtCmpDevInfoArray
 *
 * Reads the table of companion Bluetooth devices.
 */
void SCGetBtCmpDevInfoArray(SCBtCmpDevInfoArray* array) {
    SCFindByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_CMPDEV_INFO);
} // 0x803C7F80

/*
 * SCSetBtCmpDevInfoArray
 *
 * Replaces the table of companion Bluetooth devices.
 */
BOOL SCSetBtCmpDevInfoArray(const SCBtCmpDevInfoArray* array) {
    return SCReplaceByteArrayItem(array, sizeof(*array), SC_ITEM_ID_BT_CMPDEV_INFO);
} // 0x803C7F90

/*
 * SCGetBtDpdSensibility
 *
 * Reads the pointer sensitivity, clamped to 1..5 (2 when missing).
 */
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
} // 0x803C7FA0

/*
 * SCGetWpadMotorMode
 *
 * Reads the remote rumble flag (on when missing).
 */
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
} // 0x803C8010

/*
 * SCSetWpadMotorMode
 *
 * Stores the remote rumble flag.
 */
BOOL SCSetWpadMotorMode(u8 mode) {
    return SCReplaceU8Item(mode, SC_ITEM_ID_BT_MOTOR_MODE);
} // 0x803C8070

/*
 * SCGetWpadSensorBarPosition
 *
 * Reads the sensor bar position (0 below the screen, 1 above).
 */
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
} // 0x803C8080

/*
 * SCGetWpadSpeakerVolume
 *
 * Reads the remote speaker volume, at most 127 (89 when missing).
 */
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
} // 0x803C80E0

/*
 * SCSetWpadSpeakerVolume
 *
 * Stores the remote speaker volume.
 */
BOOL SCSetWpadSpeakerVolume(u8 volume) {
    return SCReplaceU8Item(volume, SC_ITEM_ID_BT_SPEAKER_VOLUME);
} // 0x803C8140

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
 * SCGetSimpleAddressRegionIdHi
 *
 * Reads the simple address item and returns the high byte of its id; fails when the item is missing or its id is
 * unset (all ones, or an all-ones byte).
 * Open: `id` and `enabled` swap callee-saved registers (r29/r30) against the target (register allocation only).
 */
BOOL SCGetSimpleAddressRegionIdHi(u8* regionIdHi) {
    u32 id;
    BOOL enabled;
    BOOL valid;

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
        valid = TRUE;
    } else {
        valid = FALSE;
    }

    if (valid) {
        *regionIdHi = TempSimpleAddress.id >> 24;
        return TRUE;
    }

    return FALSE;
} // 0x803C8150
