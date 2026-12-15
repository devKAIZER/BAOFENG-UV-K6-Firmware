#ifndef __APPALARM_H
    #define __APPALARM_H

enum{ALARM_LOCAL=0,ALARM_TONE,ALARM_CODE,ALARM_BOTH,ALARM_MODE_COUNT};
enum{ALARM_PAT_WAIL=0,ALARM_PAT_YELP,ALARM_PAT_HILO,ALARM_PAT_AIRHORN,ALARM_PAT_WHOOP,ALARM_PAT_ALL,ALARM_PATTERN_COUNT};

extern STR_ALARM       alarmDat;
/***************************************************************************/
extern void CheckAlarmDelay(void);
extern Boolean SetAlarmCode(void);
extern void AlarmTask(void);
extern void AlarmFuncSwitch(ENUM_ONOFF flag);

#endif
