/* ======================================================================================

	IFCpMgr.h

	Declare function prototypes and structures and symbols exported from the IFCPMGR.DLL.

	Copyright 2016 Interface Corporation. All rights reserved.

====================================================================================== */
#ifndef __IFCPMGR_H__
#define __IFCPMGR_H__
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------
	Callback Prototype
-----------------------------------------------------------------------------*/
typedef void (CALLBACK* LPCMCALLBACK)(PVOID User);

/*-----------------------------------------------------------------------------
	Symbols
-----------------------------------------------------------------------------*/

// WDT Config
#define CM_WDT_ACT_INTERRUPT	0
#define CM_WDT_ACT_RESET		1

// Temperature Target
#define CM_TEMP_TARGET_CPU			0
#define CM_TEMP_TARGET_BRD			1
#define CM_TEMP_TARGET_MEM			2
#define CM_TEMP_TARGET_SLOT_AREA1	3
#define CM_TEMP_TARGET_SLOT_AREA2	4
#define CM_TEMP_TARGET_SLOT_AREA3	5

// Power Target
#define CM_POWER_TARGET_EXT	0

// FAN Target
#define CM_FAN_TARGET_FAN1	0
#define CM_FAN_TARGET_FAN2	1
#define CM_FAN_TARGET_FAN3	2
#define CM_FAN_TARGET_FAN4	3

// GSense Target
#define CM_GSENSE_TARGET_SENSOR1	0

// GSense Axis
#define CM_GSENSE_AXIS_X	0
#define CM_GSENSE_AXIS_Y	1
#define CM_GSENSE_AXIS_Z	2

// EventMask
#define CM_EVENT_WDS			0x1
#define CM_EVENT_CPTHS			0x4
#define CM_EVENT_CPTLS			0x8
#define CM_EVENT_LCTHS			0x10
#define CM_EVENT_LCTLS			0x20
#define CM_EVENT_VEXTA			0x40
#define CM_EVENT_MEMTHS			0x100
#define CM_EVENT_MEMTLS			0x200
#define CM_EVENT_CPTHSA			0x10000
#define CM_EVENT_CPTLSA			0x20000
#define CM_EVENT_LCTHSA			0x40000
#define CM_EVENT_LCTLSA			0x80000
#define CM_EVENT_VSSEX			0x100000
#define CM_EVENT_VSSEY			0x200000
#define CM_EVENT_VSSEZ			0x400000
#define CM_EVENT_FAN1ST			0x1000000
#define CM_EVENT_FAN2ST			0x2000000
#define CM_EVENT_FAN3ST			0x4000000
#define CM_EVENT_FAN4ST			0x8000000
#define CM_EVENT_RAIDSE			0x40000000

#define CM_EVENT_FALL_SIG1		0x100
#define CM_EVENT_FALL_SIG2		0x200
#define CM_EVENT_FALL_SIG3		0x400
#define CM_EVENT_FALL_SIG4		0x800
#define CM_EVENT_RISE_SIG1		0x1000
#define CM_EVENT_RISE_SIG2		0x2000
#define CM_EVENT_RISE_SIG3		0x4000
#define CM_EVENT_RISE_SIG4		0x8000
#define CM_EVENT_FALL_SIG5		0x10000
#define CM_EVENT_FALL_SIG6		0x20000
#define CM_EVENT_FALL_SIG7		0x40000
#define CM_EVENT_FALL_SIG8		0x80000
#define CM_EVENT_RISE_SIG5		0x100000
#define CM_EVENT_RISE_SIG6		0x200000
#define CM_EVENT_RISE_SIG7		0x400000
#define CM_EVENT_RISE_SIG8		0x800000

#define CM_EVENT_HIMO_SWITCH	0x80000000

// Ras Notify Config
#define CM_RAS_ENABLE_EXO		0
#define CM_RAS_ENABLE_BUZZER	1
#define CM_RAS_ENABLE_ERRLED	2
#define CM_RAS_ENABLE_ALMLED	3
#define CM_RAS_ENABLE_DOUT1		4
#define CM_RAS_ENABLE_DOUT2		5
#define CM_RAS_ENABLE_DOUT3		6
#define CM_RAS_ENABLE_DOUT4		7
#define CM_RAS_ENABLE_GPLED1	12
#define CM_RAS_ENABLE_GPLED2	13
#define CM_RAS_ENABLE_GPLED3	14
#define CM_RAS_ENABLE_GPLED4	15
#define CM_RAS_ENABLE_GPLED5	16
#define CM_RAS_ENABLE_GPLED6	17
#define CM_RAS_ENABLE_GPLED7	18
#define CM_RAS_ENABLE_GPLED8	19
#define CM_RAS_ENABLE_GPLED9	20
#define CM_RAS_ENABLE_GPLED10	21

#define CM_RAS_COND_WDS			0x1
#define CM_RAS_COND_CPTHS		0x4
#define CM_RAS_COND_CPTLS		0x8
#define CM_RAS_COND_LCTHS		0x10
#define CM_RAS_COND_LCTLS		0x20
#define CM_RAS_COND_VEXTA		0x40
#define CM_RAS_COND_MEMTHS		0x100
#define CM_RAS_COND_MEMTLS		0x200
#define CM_RAS_COND_CPTHSA		0x10000
#define CM_RAS_COND_CPTLSA		0x20000
#define CM_RAS_COND_LCTHSA		0x40000
#define CM_RAS_COND_LCTLSA		0x80000
#define CM_RAS_COND_VSSEX		0x100000
#define CM_RAS_COND_VSSEY		0x200000
#define CM_RAS_COND_VSSEZ		0x400000
#define CM_RAS_COND_FAN1ST		0x1000000
#define CM_RAS_COND_FAN2ST		0x2000000
#define CM_RAS_COND_FAN3ST		0x4000000
#define CM_RAS_COND_FAN4ST		0x8000000
#define CM_RAS_COND_RAIDSE		0x40000000

// Ras Output Control
#define CM_RAS_DO_OFF			0
#define CM_RAS_DO_ON			1

// EX_SWOUT Output Control
#define CM_EXO_OFF			0
#define CM_EXO_ON			1

// Status
#define CM_STATUS_WDS			0x1
#define CM_STATUS_EXO			0x2
#define CM_STATUS_BUZZER		0x4
#define CM_STATUS_ERRLED		0x8
#define CM_STATUS_ALMLED		0x10
#define CM_STATUS_DOUT1			0x100
#define CM_STATUS_DOUT2			0x200
#define CM_STATUS_DOUT3			0x400
#define CM_STATUS_DOUT4			0x800
#define CM_STATUS_DOUT5			0x1000
#define CM_STATUS_DOUT6			0x2000
#define CM_STATUS_DOUT7			0x4000
#define CM_STATUS_DOUT8			0x8000
#define CM_STATUS_GPLED1		0x10000
#define CM_STATUS_GPLED2		0x20000
#define CM_STATUS_GPLED3		0x40000
#define CM_STATUS_GPLED4		0x80000
#define CM_STATUS_GPLED5		0x100000
#define CM_STATUS_GPLED6		0x200000
#define CM_STATUS_GPLED7		0x400000
#define CM_STATUS_GPLED8		0x800000
#define CM_STATUS_GPLED9		0x1000000
#define CM_STATUS_GPLED10		0x2000000

#define CM_ERROR_CPTHS			0x4
#define CM_ERROR_CPTLS			0x8
#define CM_ERROR_LCTHS			0x10
#define CM_ERROR_LCTLS			0x20
#define CM_ERROR_VEXTA			0x40
#define CM_ERROR_MEMTHS			0x100
#define CM_ERROR_MEMTLS			0x200
#define CM_ERROR_VSSEX			0x100000
#define CM_ERROR_VSSEY			0x200000
#define CM_ERROR_VSSEZ			0x400000
#define CM_ERROR_FAN1ST			0x1000000
#define CM_ERROR_FAN2ST			0x2000000
#define CM_ERROR_FAN3ST			0x4000000
#define CM_ERROR_FAN4ST			0x8000000
#define CM_ERROR_RAIDSE			0x40000000

#define CM_ALARM_CPTHS			0x4
#define CM_ALARM_CPTLS			0x8
#define CM_ALARM_LCTHS			0x10
#define CM_ALARM_LCTLS			0x20

// RAID Target Type
#define CM_RAID_TARGET_TYPE1	0

// S.M.A.R.T Target
#define CM_TARGET_DEVICE_NORMAL	0
#define CM_TARGET_DEVICE_RAID1	1
#define CM_TARGET_DEVICE_RAID2	2
	
// DI Mode
#define CM_DI_TARGET_DIN1		0
#define CM_DICONF_GP_IN			0x0
#define CM_DICONF_POW_SWITCH	0x1

// Notice LED Target
#define CM_LED_TARGET_ERRLED	0
#define CM_LED_TARGET_ALMLED	1

// Notice LED Pattern
#define CM_LED_PATTERN1			0
#define CM_LED_PATTERN2			1
#define CM_LED_PATTERN3			2
#define CM_LED_PATTERN4			3

// Notice LED Colors
#define CM_LED_COLOR_RED		0x01
#define CM_LED_COLOR_GREEN		0x02
#define CM_LED_COLOR_YELLOW		0x03
#define CM_LED_COLOR_BLUE		0x04
#define CM_LED_COLOR_MAGENTA	0x05
#define CM_LED_COLOR_CYAN		0x06
#define CM_LED_COLOR_WHITE		0x07

// Himo Switch Mode
#define CM_HIMO_SWITCH_GP_SWITCH	0x0
#define CM_HIMO_SWITCH_POW_SWITCH	0x1

// Firmware Version Target
#define CM_FIRM_TARGET_RASC		0
#define CM_FIRM_TARGET_BIOS		1

// TransOutputConfig Target
#define CM_TRANS_TARGET_DO		0
#define CM_TRANS_TARGET_EXO		1

// TransOutputConfig Timing
#define CM_TRANS_SYS_STOP		0
#define CM_TRANS_SYS_WAKEUP			1

// TransOutputConfig Priority
#define CM_TRANS_DAW_DISABLE		0
#define CM_TRANS_DAW_ENABLE  		1
	
/*-----------------------------------------------------------------------------
	Event Request Structure
-----------------------------------------------------------------------------*/
typedef struct _CM_EVENT_REQ {
	HANDLE			Signal;
	HWND			Wnd;
	UINT			Msg;
	LPCMCALLBACK	CallBackProc;
	PVOID			User;
} CM_EVENT_REQ, *PCM_EVENT_REQ;

/*-----------------------------------------------------------------------------
	Return Value
-----------------------------------------------------------------------------*/
#define IFCM_ERROR_SUCCESS				0
#define IFCM_ERROR_INTERNAL				0xC0000001
#define IFCM_ERROR_INVALID_PARAMETER	0xC0000002
#define IFCM_ERROR_ALREADY				0xC0000003
#define IFCM_ERROR_NOT_YET				0xC0000004
#define IFCM_ERROR_NULL_POINTER			0xC0000005
#define IFCM_ERROR_NOT_ALLOCATE			0xC0000006
#define IFCM_ERROR_INVALID_HANDLE		0xC0000007
#define IFCM_ERROR_NOT_SUPPORT			0xC0000008
#define IFCM_ERROR_NOT_LINKED			0xC0000009
#define IFCM_ERROR_INVALID_STATUS		0xC000000A

/*-----------------------------------------------------------------------------
	Function Prototype
-----------------------------------------------------------------------------*/
UINT WINAPI CmSetWDTConfig(UINT Cycle, UINT Action);
UINT WINAPI CmGetWDTConfig(UINT* pCycle, UINT* pAction);
UINT WINAPI CmStartWDT(void);
UINT WINAPI CmStopWDT(void);
UINT WINAPI CmClearWDT(void);
UINT WINAPI CmGetTemp(UINT Target, INT* pTemp);
UINT WINAPI CmSetTempLimit(UINT Target, INT LowerLimit, INT UpperLimit, INT LHysteresis, INT UHysteresis);
UINT WINAPI CmGetTempLimit(UINT Target, INT* pLowerLimit, INT* pUpperLimit, INT* pLHysteresis, INT* pUHysteresis);
UINT WINAPI CmSetTempUpperLimit(UINT Target, INT AlarmLimit, INT ErrorLimit, INT AHysteresis, INT EHysteresis);
UINT WINAPI CmGetTempUpperLimit(UINT Target, INT* pAlarmLimit, INT* pErrorLimit, INT* pAHysteresis, INT* pEHysteresis);
UINT WINAPI CmSetTempLowerLimit(UINT Target, INT AlarmLimit, INT ErrorLimit, INT AHysteresis, INT EHysteresis);
UINT WINAPI CmGetTempLowerLimit(UINT Target, INT* pAlarmLimit, INT* pErrorLimit, INT* pAHysteresis, INT* pEHysteresis);
UINT WINAPI CmGetPower(UINT Target, float* pPower);
UINT WINAPI CmSetPowerLimit(UINT Target, INT LowerLimit, INT UpperLimit, INT LHysteresis, INT UHysteresis);
UINT WINAPI CmGetPowerLimit(UINT Target, INT* pLowerLimit, INT* pUpperLimit, INT* pLHysteresis, INT* pUHysteresis);
UINT WINAPI CmSetDigitalFilter(UINT Target, INT DigitalFilter);
UINT WINAPI CmGetDigitalFilter(UINT Target, INT* pDigitalFilter);
UINT WINAPI CmGetFanRotate(UINT Target, UINT* pData);
UINT WINAPI CmSetFanAutoThreshold(UINT Target, INT LowThreshold, INT HighThreshold);
UINT WINAPI CmGetFanAutoThreshold(UINT Target, INT* pLowThreshold, INT* pHighThreshold);
UINT WINAPI CmSetFanAutoSpeed(UINT Target, UINT LowSpeed, UINT MidSpeed, UINT HighSpeed);
UINT WINAPI CmGetFanAutoSpeed(UINT Target, UINT* pLowSpeed, UINT* pMidSpeed, UINT* pHighSpeed);
UINT WINAPI CmGetGSense(UINT Target, UINT Axis, UINT* pData);
UINT WINAPI CmSetGSenseLimit(UINT Target, UINT Axis, UINT UpperLimit, UINT UHysteresis);
UINT WINAPI CmGetGSenseLimit(UINT Target, UINT Axis, UINT* pUpperLimit, UINT* pUHysteresis);
UINT WINAPI CmGetDeviceIdentify(UINT TargetDrive, UINT TargetDevice, UCHAR* pIdentify);
UINT WINAPI CmGetSmartAttribute(UINT TargetDrive, UINT TargetDevice, UCHAR* pAttribute);
UINT WINAPI CmGetSmartThreshold(UINT TargetDrive, UINT TargetDevice, UCHAR* pThreshold);
UINT WINAPI CmSetPowerOffTime(UINT Shutdown, UINT PowerOff);
UINT WINAPI CmGetPowerOffTime(UINT* pShutdown, UINT* pPowerOff);
UINT WINAPI CmSetEvent(PCM_EVENT_REQ pEvent);
UINT WINAPI CmKillEvent(void);
UINT WINAPI CmSetEventMask(UINT Mask);
UINT WINAPI CmGetEventMask(UINT* pMask);
UINT WINAPI CmGetEventFactor(UINT* pFactor);
UINT WINAPI CmSetEventMaskEx(UINT* pMask, UINT Count);
UINT WINAPI CmGetEventMaskEx(UINT* pMask, UINT Count);
UINT WINAPI CmGetEventFactorEx(UINT* pFactor, UINT Count);
UINT WINAPI CmGetControlStatus(UINT* pStatus);
UINT WINAPI CmGetErrorStatus(UINT* pStatus);
UINT WINAPI CmGetAlarmStatus(UINT* pStatus);
UINT WINAPI CmGetRaidStatus(UINT Target, UINT* pStatus);
UINT WINAPI CmGetBatStatus(UINT* pStatus);
UINT WINAPI CmInputUP(UINT* pData);
UINT WINAPI CmOutputUP(UINT Data);
UINT WINAPI CmSetDIConfig(UINT Target, UINT Mode);
UINT WINAPI CmGetDIConfig(UINT Target, UINT* pMode);
UINT WINAPI CmControlEXO(UINT Ctrl);
UINT WINAPI CmSetRasNotify(UINT Enable, UINT Condition, UINT Ctrl);
UINT WINAPI CmGetRasNotify(UINT Enable, UINT* pCondition, UINT* pCtrl);
UINT WINAPI CmControlNoticeLed(UINT Ctrl);
UINT WINAPI CmSetPatternNoticeLed(UINT Target, UINT Pattern);
UINT WINAPI CmGetPatternNoticeLed(UINT Target, UINT* pPattern);
UINT WINAPI CmSetColorNoticeLed(UINT Target, UINT Color);
UINT WINAPI CmGetColorNoticeLed(UINT Target, UINT* pColor);
UINT WINAPI CmControlGPLed(UINT Ctrl);
UINT WINAPI CmControlBuzzer(UINT Ctrl);
UINT WINAPI CmGetHimoSwitchStatus(UINT* pStatus);
UINT WINAPI CmSetHimoSwitchConfig(UINT Mode);
UINT WINAPI CmGetHimoSwitchConfig(UINT* pMode);
UINT WINAPI CmGetFirmwareVersion(UINT Target, UINT* pVersion);
UINT WINAPI CmSetTransOutputConfig(UINT Target, UINT When, UINT Control, UINT Config, UINT Mode);
UINT WINAPI CmGetTransOutputConfig(UINT Target, UINT When, UINT* pControl, UINT* pConfig, UINT* pMode);
UINT WINAPI CmWriteGPMemory(UINT Offset, PVOID Data, UINT Size);
UINT WINAPI CmReadGPMemory(UINT Offset, PVOID Data, UINT Size);

#ifdef __cplusplus
}
#endif

#endif

