#ifndef __RADIOTASK_H
#define __RADIOTASK_H

#define SIGNAL_DBM_INVALID       ((S16)32767)

extern void RfOff(void);
extern void RxReset(void);
extern void CalculateSqlLevel(void);
extern void ResetSqlLevel(void);
extern void RF_RxEnd(void);
extern void RF_TxEnd(void);
extern void RF_TxRoger(void);
extern void Radio_EnterTxMode(void);
extern Boolean Radio_IsTxAuthorized(U32 freq);
extern void RF_Task(void);
extern void Radio_SwitchBand(void);

#endif
