////////////////////////////////////////////////////////////////////////////////////
// beckpy (Python Plugin for Becky! Internet Mail)
//
// Callbacks from Becky!
//
//   shinonon 2026/12

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>
#ifndef Py_LIMITED_API
#define Py_LIMITED_API 0x030e0000
#endif
#include <Python.h>
#include "BeckyAPI.h"
#include "BkCommon.h"
#include "pyapi.h"
#include "pycallback.h"
#include "version.h"
#ifndef PY_SSIZE_T_CLEAN
#define PY_SSIZE_T_CLEAN
#endif

PyObject *g_startup_list = NULL;

const char * const becky_callbacks[BKCB_COUNT] = {
    "BKC_OnStart",
    "BKC_OnExit",
    "BKC_OnMenuInit",
    "BKC_OnOpenFolder",
    "BKC_OnOpenMail",
    "BKC_OnEveryMinute",
    "BKC_OnOpenCompose",
    "BKC_OnOutgoing",
    "BKC_OnKeyDispatch",
    "BKC_OnRetrieve",
    "BKC_OnSend",
    "BKC_OnFinishRetrieve",
    "BKC_OnPlugInSetup",
    "BKC_OnPlugInInfo",
    "BKC_OnDragDrop",
    "BKC_OnBeforeFilter2",
    "BKC_OnFolderChanged"
};

extern bool SendEOFToInteractiveConsole();
extern void ProcessMessages();

#ifdef __cplusplus
extern "C"{
#endif

////////////////////////////////////////////////////////////////////////
// Called when the program is started and the main window is created.
int WINAPI BKC_OnStart()
{
    /*
    Since BKC_OnStart is called after Becky!'s main window is
    created, at least BKC_OnMenuInit with BKC_MENU_MAIN is called
    before BKC_OnStart. So, do not assume BKC_OnStart is called
    prior to any other callback.
    */
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnStart]);
            if(func && PyCallable_Check(func)) {
                PyObject *pValue = PyObject_CallObject(func, NULL);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when the main window is closing.
int WINAPI BKC_OnExit()
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnExit]);
            if(func && PyCallable_Check(func)) {
                PyObject *pValue = PyObject_CallObject(func, NULL);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
                {
                    PyThreadState *_save = PyEval_SaveThread();
                    ProcessMessages();
                    PyEval_RestoreThread(_save);
                }
            }
        }
    }
    Py_DECREF(g_startup_list);
    PyGILState_Release(gstate);
    ProcessMessages();
    if (thCon) {
        SendEOFToInteractiveConsole();
        ProcessMessages();
        if (WaitForSingleObject(thCon, 0) != WAIT_OBJECT_0) {
            TerminateThread(thCon, 0);
        }
    }
    PyEval_RestoreThread(main_thread_state);
    Py_FinalizeEx();
    // Return -1 if you don't want to quit.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when menu is intialized.
int WINAPI BKC_OnMenuInit(HWND hWnd, HMENU hMenu, int nType)
{
    switch (nType) {
    case BKC_MENU_MAIN:
        {
            /* Sample of adding menu items
            HMENU hSubMenu = GetSubMenu(hMenu, 4);
            // Define CmdProc as "void WINAPI CmdProc(HWND, LPARAM)"
            UINT nID = bka.RegisterCommand("Information about this Command", nType,CmdProc);
            AppendMenu(hSubMenu, MF_STRING, nID, "&Menu item");
            */
            init_beckpy();
            HMENU hSubMenu = GetSubMenu(hMenu, 4);
            HMENU hBeckpyMenu = CreatePopupMenu();
            UINT nID = bka.RegisterCommand("beckpyConsole", nType, ConsoleProc);
            //UINT nID2 = bka.RegisterCommand("beckpyRestart", nType, ReloadModuleProc);
            if (!bka.GetUILanguage || tolower(bka.GetUILanguage()[0]) == 'j') {
                LPSTR sjis = bka.UTF_8("コンソールウィンドウを開く", FALSE);
                AppendMenu(hBeckpyMenu, MF_STRING, nID, sjis);
                bka.Free(sjis);
                //AppendMenu(hBeckpyMenu, MF_STRING, nID2, "Startupスクリプトを再読み込み");
            } else {
                AppendMenu(hBeckpyMenu, MF_STRING, nID, "Open Python Console");
                //AppendMenu(hBeckpyMenu, MF_STRING, nID2, "Reload Startup");
            }
            AppendMenu(hSubMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hSubMenu, MF_POPUP, (UINT_PTR)hBeckpyMenu, "beckpy");
            /* If needed, you can register the command UI update callback.
            // Define CmdUIProc as "UINT WINAPI CmdUIProc(HWND, LPARAM)"
            bka.RegisterUICallback(nID, CmdUIProc);
            */
        }
    case BKC_MENU_LISTVIEW:
    case BKC_MENU_TREEVIEW:
    case BKC_MENU_MSGVIEW:
    case BKC_MENU_MSGEDIT:
    case BKC_MENU_TASKTRAY:
    case BKC_MENU_COMPOSE:
    case BKC_MENU_COMPEDIT:
    case BKC_MENU_COMPREF:
        {
            PyGILState_STATE gstate = PyGILState_Ensure();
            if (g_startup_list && PyList_Check(g_startup_list)) {
                for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
                    PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
                    PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
                    PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
                    PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnMenuInit]);
                    if(func && PyCallable_Check(func)) {
                        PyObject *pArgs = PyTuple_Pack(3,
                            PyLong_FromUnsignedLong((unsigned long)hWnd),
                            PyLong_FromUnsignedLong((unsigned long)hMenu),
                            PyLong_FromLong(nType));
                        PyObject *pValue = PyObject_CallObject(func, pArgs);
                        Py_DECREF(pArgs);
                        if(pValue) {
                            Py_DECREF(pValue);
                        } else {
                            PyErr_Clear();
                        }
                    }
                }
            }
            PyGILState_Release(gstate);
        }
        break;
    default:
        break;
    }
    // Always return 0.
    return 0;
}


////////////////////////////////////////////////////////////////////////
// Called when a folder is opened.
int WINAPI BKC_OnOpenFolder(LPCTSTR lpFolderID)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnOpenFolder]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(1, PyUnicode_Decode(lpFolderID ? lpFolderID : "", lpFolderID ? strlen(lpFolderID) : 0, "cp932", "ignore"));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when a mail is selected.
int WINAPI BKC_OnOpenMail(LPCTSTR lpMailID)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnOpenMail]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(1, PyUnicode_Decode(lpMailID ? lpMailID : "", lpMailID ? strlen(lpMailID) : 0, "cp932", "ignore"));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called every minute.
int WINAPI BKC_OnEveryMinute()
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnEveryMinute]);
            if(func && PyCallable_Check(func)) {
                PyObject *pValue = PyObject_CallObject(func, NULL);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when a compose windows is opened.
int WINAPI BKC_OnOpenCompose(HWND hWnd, int nMode/* See COMPOSE_MODE_* in BeckyApi.h */)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnOpenCompose]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(2,
                    PyLong_FromUnsignedLong((unsigned long)hWnd),
                    PyLong_FromLong(nMode));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when the composing message is saved.
int WINAPI BKC_OnOutgoing(HWND hWnd, int nMode/* 0:SaveToOutbox, 1:SaveToDraft, 2:SaveToReminder*/) 
{
    int res = 0;
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnOutgoing]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(2,
                    PyLong_FromUnsignedLong((unsigned long)hWnd),
                    PyLong_FromLong(nMode));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    long val = PyLong_AsLong(pValue);
                    if (!PyErr_Occurred()) {
                        res = (int)val;
                    } else {
                        PyErr_MessageBox();
                    }
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Return -1 if you do not want to send it yet.
    return res;
}

////////////////////////////////////////////////////////////////////////
// Called when a key is pressed.
int WINAPI BKC_OnKeyDispatch(HWND hWnd, int nKey/* virtual key code */, int nShift/* Shift state. 0x40=Shift, 0x20=Ctrl, 0x60=Shift+Ctrl, 0xfe=Alt*/)
{
    int res = 0;
    // Return TRUE if you want to suppress subsequent command associated to this key.
    if (nKeyConsole && nKey == nKeyConsole && nShift == nShiftConsole) {
        ConsoleProc(0, 0);
        return 1;
    } else if (nKeyReload && nKey == nKeyReload && nShift == nShiftReload) {
        //ReloadModuleProc(0, 0);
        //return 1;
    }
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnKeyDispatch]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(3,
                    PyLong_FromUnsignedLong((unsigned long)hWnd),
                    PyLong_FromLong(nKey),
                    PyLong_FromLong(nShift));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    long val = PyLong_AsLong(pValue);
                    if (!PyErr_Occurred()) {
                        res = (int)val;
                    } else {
                        PyErr_MessageBox();
                    }
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
            if (res) break;
        }
    }
    PyGILState_Release(gstate);
    return res;
}

////////////////////////////////////////////////////////////////////////
// Called when a message is retrieved and saved to a folder
int WINAPI BKC_OnRetrieve(LPCTSTR lpMessage/* Message source*/, LPCTSTR lpMailID/* Mail ID*/)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnRetrieve]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(2,
                    PyBytes_FromStringAndSize(lpMessage ? lpMessage : "", lpMessage ? strlen(lpMessage) : 0),
                    PyUnicode_Decode(lpMailID ? lpMailID : "", lpMailID ? strlen(lpMailID) : 0, "cp932", "ignore"));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when a message is spooled
int WINAPI BKC_OnSend(LPCTSTR lpMessage/* Message source */)
{
    // Return BKC_ONSEND_PROCESSED, if you have processed this message
    // and don't need Becky! to send it.
    // Becky! will move this message to Sent box when the sending
    // operation is done.
    // CAUTION: You are responsible for the destination of this
    // message if you return BKC_ONSEND_PROCESSED.

    // Return BKC_ONSEND_ERROR, if you want to cancel the sending operation.
    // You are responsible for displaying an error message.
    int res = 0;
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnSend]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(1,
                    PyBytes_FromStringAndSize(lpMessage ? lpMessage : "", lpMessage ? strlen(lpMessage) : 0));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    long val = PyLong_AsLong(pValue);
                    if (!PyErr_Occurred()) {
                        res = (int)val;
                    } else {
                        PyErr_MessageBox();
                    }
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
            if (res) break;
        }
    }
    PyGILState_Release(gstate);
    // Return 0 to proceed the sending operation.
    return res;
}

////////////////////////////////////////////////////////////////////////
// Called when all messages are retrieved
int WINAPI BKC_OnFinishRetrieve(int nNumber/* Number of messages*/)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnFinishRetrieve]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(1,
                    PyLong_FromLong(nNumber));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // Always return 0.
    return 0;
}


////////////////////////////////////////////////////////////////////////
// Called when plug-in setup is needed.
int WINAPI BKC_OnPlugInSetup(HWND hWnd)
{
    // Return nonzero if you have processed.
    // return 1;
    MessageBox(hWnd, "beckpy Ver." BECKPY_VERSION "\n"
        "(with Python Ver." PY_VERSION ")",
        "beckpy", MB_ICONINFORMATION | MB_OK);
    return 1;
}


////////////////////////////////////////////////////////////////////////
// Called when plug-in information is being retrieved.
typedef struct tagBKPLUGININFO
{
    char szPlugInName[80]; // Name of the plug-in
    char szVendor[80]; // Name of the vendor
    char szVersion[80]; // Version string
    char szDescription[256]; // Short description about this plugin
} BKPLUGININFO, *LPBKPLUGININFO;

int WINAPI BKC_OnPlugInInfo(LPBKPLUGININFO lpPlugInInfo)
{
    strcpy(lpPlugInInfo->szPlugInName, "beckpy");
    strcpy(lpPlugInInfo->szVendor, "shinonon");
    strcpy(lpPlugInInfo->szVersion, BECKPY_VERSION);
    strcpy(lpPlugInInfo->szDescription, "Python Plugin for Becky! Internet Mail");
    // Always return 0.
    return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when drag and drop operation occurs.
int WINAPI BKC_OnDragDrop(LPCSTR lpTgt, LPCSTR lpSrc, int nCount, int dropEffect)
{
    int res = 0;
    /*
    lpTgt:  A folder ID of the target folder.
            You can assume it is a root mailbox, if the string
            contains only one '\' character.
    lpSrc:  Either a folder ID or mail IDs. Multiple mail IDs are
            separated by '\n' (0x0a).
            You can assume it is a folder ID, if the string
            doesn't contain '?' character.
    nCount: Number of items to be dropped.
            It can be more than one, if you drop mail items.
    dropEffect: Type of drag and drop operation
            1: Copy
            2: Move
            4: Link (Used for filtering setup in Becky!)
    */
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnDragDrop]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(4,
                    PyUnicode_Decode(lpTgt ? lpTgt : "", lpTgt ? strlen(lpTgt) : 0, "cp932", "ignore"),
                    PyUnicode_Decode(lpSrc ? lpSrc : "", lpSrc ? strlen(lpSrc) : 0, "cp932", "ignore"),
                    PyLong_FromLong(nCount),
                    PyLong_FromLong(dropEffect));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    long val = PyLong_AsLong(pValue);
                    if (!PyErr_Occurred()) {
                        res = (int)val;
                    } else {
                        PyErr_MessageBox();
                    }
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
            if(res) break;
        }
    }
    PyGILState_Release(gstate);
    // If you want to cancel the default drag and drop action,
    // return -1;
    // Do not assume the default action (copy, move, etc.) is always
    // processed, because other plug-ins might cancel the operation.
    return res;
}


////////////////////////////////////////////////////////////////////////
// Called when a message was retrieved and about to be filtered.
int WINAPI BKC_OnBeforeFilter2(LPCSTR lpMessage, LPCSTR lpMailBox, int* lpnAction, char** lppParam)
{
    int res = BKC_FILTER_DEFAULT;
    /*
    lpMessage: A complete message source, which ends with
    "<CRLF>.<CRLF>".
    lpnAction:  [out] Returns the filtering action to be applied.
        #define ACTION_NOTHING      -1  // Do nothing
        #define ACTION_MOVEFOLDER   0   // Move to a folder
        #define ACTION_COLORLABEL   1   // Set the color label
        #define ACTION_SETFLAG      2   // Set the flag
        #define ACTION_SOUND        3   // Make a sound
        #define ACTION_RUNEXE       4   // Run executable file
        #define ACTION_REPLY        5   // Reply to the message
        #define ACTION_FORWARD      6   // Forward the message
        #define ACTION_LEAVESERVER  7   // Leave/delete on the server.
        #define ACTION_ADDHEADER    8   // Add "X-" header to the top of the message. (Plug-in only feature)
    lpMailBox: ID of the mailbox that is retrieving the message. (XXXXXXXX.mb\)
    lppParam:   [out] Returns the pointer to the filtering parameter string.
        ACTION_MOVEFOLDER:  Folder name.
                            e.g. XXXXXXXX.mb\FolderName\
                            or \FolderName\ (begin with '\') to use
                            the mailbox the message belongs.
        ACTION_COLORLABEL:  Color code(BGR) in hexadecimal. e.g. 0088FF
        ACTION_SETFLAG:     "F" to set flag. "R" to set read.
        ACTION_SOUND:       Name of the sound file.
        ACTION_RUNEXE:      Command line to execute. %1 will be replaced with the path to the file that contains the entire message.
        ACTION_REPLY:       Path to the template file without extension.
                                e.g. #Reply\MyReply
        ACTION_FORWARD:     Path to the template file without extension. + "*" + Address to forward.
                                e.g. #Forward\MyForward*mail@address
                                     *mail@address (no template)
        ACTION_LEAVESERVER: The string consists of one or two decimals. The second decimal is optional.
                            Two decimals must be separated with a space.
                            First decimal   1: Delete the message from the server.
                                            0: Leave the message on the server.
                            Second decimal  1: Do not store the message to the folder.
                                            0: Store the message to the folder. (default action)
                            e.g. 0 (Leave the message on the server.)
                                 1 1 (Delete the message on the server and do not save. (Means KILL))
        ACTION_ADDHEADER    "X-Header:data" that will be added at the top of the incoming message.
                            You can specify multiple headers by separating CRLF, but each header must
                            begin with "X-". e.g. "X-Plugindata1: test\r\nX-Plugindata2: test2";
    */
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnBeforeFilter2]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(2,
                    PyBytes_FromStringAndSize(lpMessage ? lpMessage : "", lpMessage ? strlen(lpMessage) : 0),
                    PyUnicode_Decode(lpMailBox ? lpMailBox : "", lpMailBox ? strlen(lpMailBox) : 0, "cp932", "ignore"));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    int action;
                    const char* param;
                    if (PyArg_ParseTuple(pValue, "iis", &res, &action, &param)) {
                        if (res != BKC_FILTER_DEFAULT && action != ACTION_NOTHING) {
                            *lpnAction = action;
                            lppParam[0] = bka.UTF_8(param, FALSE);
                        }
                    } else {
                        PyErr_MessageBox();
                    }
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
            if(res != BKC_FILTER_DEFAULT) break;
        }
    }
    PyGILState_Release(gstate);
    /* Return values
    BKC_FILTER_DEFAULT  Do nothing and apply default filtering rules.
    BKC_FILTER_PASS     Apply default filtering rules after applying the rule it returns.
    BKC_FILTER_DONE     Do not apply default rules.
    BKC_FILTER_NEXT     Request Becky! to call this callback again so that another rules can be added.
    */
    return res;
}

int WINAPI BKC_OnFolderChanged(int nEvent, LPCSTR lpFolderID, LPCSTR lpOldID)
{
    /*
    nEvent:     何が変わったか（この名前は BeckyApi.h には定義されて
                いません。使うときは自分で定義してください）
        0 (BKC_FOLDER_CONTENTS):  フォルダーの中身が変わった（メールの
                                  追加・削除・移動、状態の変化など）。
                                  何が変わったかは知らせません。
                                  BKA_GetMailListW で調べてください。
        1 (BKC_FOLDER_CREATED):   フォルダーを作った（コピーした）。
                                  新しいフォルダーは仮の名前で作られ、
                                  利用者が名前を入力すると
                                  BKC_FOLDER_RENAMED が続きます。
        2 (BKC_FOLDER_RENAMED):   フォルダーの名前を変えた、または移動
                                  した（ごみ箱への移動を含む）。
        3 (BKC_FOLDER_DELETED):   フォルダーを削除した。
    lpFolderID: フォルダーの ID。BKC_FOLDER_DELETED のときは、削除する
                前の ID です。
    lpOldID:    BKC_FOLDER_RENAMED のときは、前の ID。ほかのときは NULL。

    Becky! は変化を 1 秒ほどためてから、変化ごとに 1 回ずつこの関数を
    呼びます。同じフォルダーの中身の変化は 1 回にまとめます。
    フォルダーの名前を変えたり移動したりすると、その下のフォルダーの
    ID も変わりますが、呼ばれるのはそのフォルダーの分だけです。
    IMAP のフォルダーを作った・名前を変えた・削除したときは呼ばれません。
    中身の変化は知らせます。
    この関数の中でプラグインが変えたものは、次の回に知らせます。
    Becky! がフォルダーのファイル（「Folder.idx」など）を書くのは、
    変化より後のことがあります（利用者がフォルダーを移ったときなど）。
    書いたときにも BKC_FOLDER_CONTENTS を知らせるので、これらの
    ファイルを直接読むプラグインは、そのフォルダーの最後の通知の後で
    （数秒待ってから、など）読んでください。
    */
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
            PyObject* item_dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* func = PyDict_GetItemString(item_dict, becky_callbacks[BKCB_OnFolderChanged]);
            if(func && PyCallable_Check(func)) {
                PyObject *pArgs = PyTuple_Pack(3,
                    PyLong_FromLong(nEvent),
                    PyUnicode_Decode(lpFolderID ? lpFolderID : "", lpFolderID ? strlen(lpFolderID) : 0, "cp932", "ignore"),
                    PyUnicode_Decode(lpOldID ? lpOldID : "", lpOldID ? strlen(lpOldID) : 0, "cp932", "ignore"));
                PyObject *pValue = PyObject_CallObject(func, pArgs);
                Py_DECREF(pArgs);
                if(pValue) {
                    Py_DECREF(pValue);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
    PyGILState_Release(gstate);
    // 常に 0 を返してください。
    return 0;
}

void WINAPI CmdCallback(HWND hWnd, LPARAM lParam)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_callback_list) {
        // 実行中の要素削除に備えてスナップショットを作成
        PyObject* snapshot = PySequence_List(g_callback_list);
        if (snapshot) {
            Py_ssize_t len = PyList_Size(snapshot);
            //char tmp[16];
            //sprintf(tmp, "%d", len);
            //MessageBox(0,tmp,"beckpy",0);
            for (Py_ssize_t i = 0; i < len; i++) {
                PyObject* entry = PyList_GetItem(snapshot, i);
                PyObject* weakref;
                const char* comment;
                int target;
                int id;
                if(PyArg_ParseTuple(entry, "Osii", &weakref, &comment, &target, &id)) {
                    PyObject* func = NULL;
                    if (id != (lParam & 0xffff)) continue;
                    int rc = PyWeakref_GetRef(weakref, &func);
                    if (rc < 0) {
                        PyErr_MessageBox();
                    } else if (rc == 0) {
                        // 既に破棄済みなので次
                        continue;
                    } else {
                        PyObject* args = Py_BuildValue("(ii)", hWnd, lParam);
                        if (args) {
                            PyObject* res = PyObject_Call(func, args, NULL);
                            if (res == NULL) {
                                PyErr_MessageBox();
                            } else {
                                Py_DECREF(res);
                            }
                        }
                        Py_XDECREF(args);
                        Py_DECREF(func);
                    }
                } else {
                    PyErr_MessageBox();
                }
            }
            Py_DECREF(snapshot);
        }
    }
    PyGILState_Release(gstate);
}

UINT WINAPI UICallback(HWND hWnd, LPARAM lParam)
{
    UINT result = 0;
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_uicallback_list) {
        // 実行中の要素削除に備えてスナップショットを作成
        PyObject* snapshot = PySequence_List(g_uicallback_list);
        if (snapshot) {
            Py_ssize_t len = PyList_Size(snapshot);
            for (Py_ssize_t i = 0; i < len; i++) {
                PyObject* entry = PyList_GetItem(snapshot, i);
                PyObject* weakref;
                int id;
                if(PyArg_ParseTuple(entry, "Oi", &weakref, &id)) {
                    PyObject* func = NULL;
                    if (id != (lParam & 0xffff)) continue;
                    int rc = PyWeakref_GetRef(weakref, &func);
                    if (rc < 0) {
                        PyErr_MessageBox();
                    } else if (rc == 0) {
                        // 既に破棄済みなので次
                        continue;
                    } else {
                        PyObject* args = Py_BuildValue("(ii)", hWnd, lParam);
                        if (args) {
                            PyObject* res = PyObject_Call(func, args, NULL);
                            if (res == NULL) {
                                PyErr_MessageBox();
                            } else {
                                result = PyLong_AsUnsignedLong(res);
                                if (result == (unsigned long)-1 && PyErr_Occurred()) {
                                    PyErr_Clear();
                                    result = 0;
                                }
                                Py_DECREF(res);
                            }
                        }
                        Py_XDECREF(args);
                        Py_DECREF(func);
                    }
                } else {
                    PyErr_MessageBox();
                }
            }
            Py_DECREF(snapshot);
        }
    }
    PyGILState_Release(gstate);
    return(result);
}

#ifdef __cplusplus
}
#endif
