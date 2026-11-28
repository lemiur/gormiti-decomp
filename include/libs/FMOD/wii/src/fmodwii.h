/*
 * fmodwii.h: the Wii-specific part of FMOD Ex's public API: the Wii Remote speaker commands and the
 * controller-speaker routing of a channel. Minimal: only the declarations in use. Names: Gormiti DWARF
 * (FMOD_WII_CONTROLLER_CMD, fmod_output_revolution.cpp) and the link map.
 */
#ifndef _FMODWII_H
#define _FMODWII_H

#include <libs/FMOD/src/fmod.h>

// A command for the speaker of a Wii Remote (Gormiti DWARF, size 4).
typedef enum {
    FMOD_WII_CONTROLLER_CMD_SPEAKER_ON = 0,
    FMOD_WII_CONTROLLER_CMD_SPEAKER_OFF = 1,
    FMOD_WII_CONTROLLER_CMD_SPEAKER_MUTE = 2,
    FMOD_WII_CONTROLLER_CMD_SPEAKER_UNMUTE = 3
} FMOD_WII_CONTROLLER_CMD;

// Channel::setControllerSpeaker bits: the Wii Remotes whose speaker plays the channel, and whether the TV
// keeps playing it too (names invented; meanings from ChannelRevolution::setControllerSpeaker).
#define FMOD_WII_CONTROLLERSPEAKER_REMOTE0  0x00000001
#define FMOD_WII_CONTROLLERSPEAKER_REMOTE1  0x00000002
#define FMOD_WII_CONTROLLERSPEAKER_REMOTE2  0x00000004
#define FMOD_WII_CONTROLLERSPEAKER_REMOTE3  0x00000008
#define FMOD_WII_CONTROLLERSPEAKER_TV       0x00000010

// The Wii settings a game passes to System::init as its extradriverdata (Gormiti DWARF, size 0xC).
typedef struct FMOD_WII_INFO {
    int dvdreadpriority;            // 0x00, the priority of FMOD's DVD reads (0 to 3)
    int muteremotespeakerifnosound; // 0x04, mute a Wii Remote's speaker while no channel plays on it
    int audiolibsinitialized;       // 0x08, the game has already initialised AI, AX and MIX
} FMOD_WII_INFO;

#ifdef __cplusplus
extern "C" {
#endif

FMOD_RESULT F_API FMOD_Wii_Controller_Command( int controller, FMOD_WII_CONTROLLER_CMD command );
FMOD_RESULT F_API FMOD_Channel_SetControllerSpeaker( FMOD_CHANNEL *channel, unsigned int controllerspeaker );
FMOD_RESULT F_API FMOD_Channel_SetControllerSpeakerSubchannel( FMOD_CHANNEL *channel,
                                                               unsigned int controllerspeaker, int subchannel );

#ifdef __cplusplus
}
#endif

#endif /* _FMODWII_H */
