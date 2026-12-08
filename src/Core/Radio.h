#ifndef __RADIO_H
    #define __RADIO_H
 
extern const U8 MOD_LIST[10];
extern const U16 stepList[9];

extern void ListFlagSet(U8  *listbuf,U16 Data,U8  val);
extern void GetHardWorkBand(U16 freq);
extern U8 GetCTSDCSType(U16 CTSDCSNum);
extern void RadioConfig_Init(void);
extern Boolean CheckFreqInRange(U32 freq);
extern Boolean CheckChannelActive(U16 curChanNum,U8  isScan);
extern void ChannelCheckActiveAll(void);
extern void VfoFrequency2Buf(U32 freq,U8  *dest,U8  len);
extern U16 SeekActiveChannel_Up(U16 curChanNum, U8  isScan);
extern U16 SeekActiveChannel_Down(U16 curChanNum, U8  isScan);

extern void ChannelNumChangeRead(U8  isScan,U8  isTypeIn);
extern void ChannelUp(U8 isScan, U8 brocast);
extern void ChannelDown(U8 isScan, U8 brocast);
extern void ChannelNumTypeIn(STR_INPUTBOX *input);
extern void VfoFreqUp(U8 isScan);
extern void VfoFreqDown(U8 isScan);
extern void VfoFreqSave(void);
extern void VfoFreqTypeIn(STR_INPUTBOX *input);

extern void Radio_SwitchChannelOrVfo(void);
extern void Radio_SwitchAOrB(void);
extern void Radio_ReverseOff(void);
extern void Radio_ReverseSwitch(void);

extern void Radio_SynchronizeFrequencyPair(U8 flagAB);
extern void ChannleVfoDataInit(U8 flagAB,U8 readFlag);
extern void RadioVfoInfo_Init(void);
extern void CalculateVfoTxFreq(void);
extern void Radio_UpdateVfoBandFlag(void);
extern void Radio_SetBandFlagForFrequency(U32 frequency);
extern Boolean Radio_SetVfoScanBand(U8 band);
extern void Radio_MonitorConfigInit(void);
extern void Radio_MonitorConfigRefresh(void);
extern STR_CH_VFO_INFO *Radio_GetMonitorChannel(U8 monitorIndex);
extern Boolean Radio_MonitorChannelAvailable(U8 monitorIndex);
extern U8 Radio_GetOperationMonitorIndex(void);
extern void Radio_SetMonitorFrequencyStep(U8 monitorIndex, U8 step);

extern void Radio_MenuContextEnter(void);
extern U8 Radio_MenuContextIndex(void);
extern STR_CH_VFO_INFO *Radio_MenuContextGet(void);
extern U16 Radio_MenuContextChannelNumber(void);
extern void Radio_MenuContextUpdateFrequencyPair(void);
extern void Radio_MenuContextUpdateTxFrequency(void);
extern void Radio_MenuContextReadChannelRecord(STR_CHANNEL *record, U8 *name);
extern void Radio_MenuContextSave(void);
#endif
