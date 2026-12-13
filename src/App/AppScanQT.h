#ifndef __APPSCANQT_H
#define __APPSCANQT_H

typedef enum
{
    SCANQT_OFF = 0,
    SCANQT_STEPUP,
    SCANQT_WAIT,
    SCANQT_STOP
} ENUM_SCANQT;

enum
{
    SCAN_SUBAUDIO_NONE,
    SCAN_SUBAUDIO_CTCS,
    SCAN_SUBAUDIO_DCS
};

typedef struct
{
    ENUM_SCANQT state; // 
    U16 timeOut;       // 
    U8 dcsCtsType;     // 
    U32 dcsCtsDat;
    U8 isStandarDCS;
    U16 dcsIndex;
    U8 dcsInverted;
    U8 monitorIndex; /* 0=A, 1=B, 2=C, 3=D: entry selected on entry */
    STR_CH_VFO_INFO *context; /* entry the tone scan listens on */
} STR_REMOTESCANQT;

extern STR_REMOTESCANQT g_ScanQTInfo;
extern void EnterRemoteScanQTMode(void);
extern void ExitRemoteScanQTMode(void);
extern void TaskRemoteScanQT(void);
extern void KeyProcess_ScanQt(U8 keyEvent);

#endif
