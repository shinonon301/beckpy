////////////////////////////////////////////////////////////////////////////////////
// beckpy (Python Plugin for Becky! Internet Mail)
//
// Python Callback header
//
//   shinonon 2026/12

#ifndef _PYCALLBACK_H
#define _PYCALLBACK_H

#include "BeckyAPI.h"
extern CBeckyAPI bka; // You can have only one instance in a project.

enum Becky_Callback {
    BKCB_OnStart = 0,
    BKCB_OnExit,
    BKCB_OnMenuInit,
    BKCB_OnOpenFolder,
    BKCB_OnOpenMail,
    BKCB_OnEveryMinute,
    BKCB_OnOpenCompose,
    BKCB_OnOutgoing,
    BKCB_OnKeyDispatch,
    BKCB_OnRetrieve,
    BKCB_OnSend,
    BKCB_OnFinishRetrieve,
    BKCB_OnPlugInSetup,
    BKCB_OnPlugInInfo,
    BKCB_OnDragDrop,
    BKCB_OnBeforeFilter2,
    BKCB_OnFolderChanged,
    BKCB_COUNT
};
extern const char * const becky_callbacks[];

extern HANDLE thCon;
extern DWORD thConId;
extern PyThreadState* main_thread_state;

extern void clear_startupmodule(int i);
extern int init_beckpy(void);
extern void WINAPI ConsoleProc(HWND hWnd, LPARAM lParam);
extern void WINAPI ReloadModuleProc(HWND hWnd, LPARAM lParam);
extern int nKeyConsole;
extern int nKeyReload;
extern int nShiftConsole;
extern int nShiftReload;
extern PyObject* g_callback_list;
extern PyObject* g_uicallback_list;
extern PyObject* g_startup_list;

#ifdef __cplusplus
extern "C"{
#endif
extern void WINAPI CmdCallback(HWND hWnd, LPARAM lParam);
extern UINT WINAPI UICallback(HWND hWnd, LPARAM lParam);
#ifdef __cplusplus
}
#endif


#endif  // _PYAPI_H
