////////////////////////////////////////////////////////////////////////////////////
// beckpy (Python Plugin for Becky! Internet Mail)
//
// beckpy main
//
//   shinonon  2026/12

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>
#define Py_LIMITED_API 0x030e0000
#include <Python.h>
#include "BeckyAPI.h"
#include "BkCommon.h"
#include "pyapi.h"
#include "pycallback.h"
#include "version.h"
#ifndef PY_SSIZE_T_CLEAN
#define PY_SSIZE_T_CLEAN
#endif

CBeckyAPI bka; // You can have only one instance in a project.

BOOL initialized = FALSE;
HINSTANCE g_hInstance = NULL;
HANDLE thCon = NULL;
DWORD thConId = 0;
PyThreadState* main_thread_state;
HWND hwndcon;
char szIni[_MAX_PATH+2]; // Ini file to save your plugin settings.
int nKeyConsole = 0, nKeyReload = 0;
int nShiftConsole = 0, nShiftReload = 0;

void regist_callback(int idx)
{
    if (g_startup_list && PyList_Check(g_startup_list) && idx < PyList_Size(g_startup_list)) {
        PyObject* entry = PyList_GetItem(g_startup_list, idx); // 借りた参照
        PyObject* item_module = PyTuple_GetItem(entry, 0); // 借りた参照
        PyObject* pdict = PyTuple_GetItem(entry, 3); // 借りた参照
        if(item_module && pdict && PyDict_Check(pdict)) {
            PyDict_Clear(pdict);
            for(int j = 0; j < BKCB_COUNT; j++) {
                PyObject* func = PyObject_GetAttrString(item_module, becky_callbacks[j]);
                if(func) {
                    if(PyDict_SetItemString(pdict, becky_callbacks[j], func) < 0) {
                        PyErr_Clear();
                    }
                    Py_XDECREF(func);
                } else {
                    PyErr_Clear();
                }
            }
        }
    }
}

int init_startupmodules(void)
{
    WIN32_FIND_DATAA findFileData;
    char path[_MAX_PATH], fpath[_MAX_PATH];
    strncpy(path, bka.GetDataFolder(), sizeof(path) - 1);
    strncat(path, "PlugIns\\beckpy\\bkstartup\\", sizeof(path) - strlen(path) - 1);
    strncpy(fpath, path, sizeof(fpath) - 1);
    strncat(fpath, "*.py", sizeof(fpath) - strlen(fpath) - 1);
    HANDLE hFind = FindFirstFileA(fpath, &findFileData);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                char name[_MAX_PATH], pyname[_MAX_PATH], filename[_MAX_PATH];
                strncpy(filename, path, sizeof(filename) - 1);
                strncat(filename, findFileData.cFileName, sizeof(filename) - strlen(filename) - 1);
                strncpy(pyname, findFileData.cFileName, sizeof(pyname)-1);
                char *dot = strrchr(pyname, '.');
                if (dot) {
                    *dot = '\0';
                    strcpy(name, "bkstartup.");
                    strncat(name, pyname, sizeof(name) - strlen(name) - 1);
                    PyGILState_STATE gstate = PyGILState_Ensure();
                    PyObject* pName = PyUnicode_FromString(name);
                    bool ok = TRUE;
                    for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
                        PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
                        PyObject* item_name = PyTuple_GetItem(entry, 1); // 借りた参照
                        if (PyObject_RichCompareBool(item_name, pName, Py_EQ) == 1) {
                            ok = FALSE;
                            break;
                        }
                    }
                    if(ok) {
                        PyObject* pFileName = PyUnicode_FromString(filename);
                        PyObject* module = PyImport_Import(pName);
                        if (!module) {
                            PyErr_MessageBox();
                            Py_DECREF(pName);
                            Py_DECREF(pFileName);
                        } else {
                            PyObject* pdict = PyDict_New();
                            PyObject* entry = PyTuple_Pack(4, module, pName, pFileName, pdict);
                            Py_DECREF(module);
                            Py_DECREF(pName);
                            Py_DECREF(pFileName);
                            Py_DECREF(pdict);
                            if (PyList_Append(g_startup_list, entry) < 0) {
                                Py_DECREF(entry);
                                continue;
                            } else {
                                // callback登録
                                regist_callback(PyList_Size(g_startup_list) - 1);
                            }
                            Py_DECREF(entry); // リストに所有権が移ったため解放
                        }
                    } else {
                        Py_DECREF(pName);
                    }
                    PyGILState_Release(gstate);
                }
            }
        } while (FindNextFileA(hFind, &findFileData) != 0);
        FindClose(hFind);
    }
    return 0;
}

#ifdef __cplusplus
extern "C"{
#endif
extern int WINAPI BKC_OnStart();
#ifdef __cplusplus
}
#endif

bool reload_module(int idx)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    PyObject* entry = PyList_GetItem(g_startup_list, idx); // 借りた参照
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
    }
    PyObject *pReloadModule = PyImport_ReloadModule(item_module);
    if(pReloadModule) {
        //Py_DECREF(item_module);   //↓のSetItemで古いitem_moduleの参照は外れる
        PyTuple_SetItem(entry, 0, pReloadModule);
        if(item_dict && PyDict_Check(item_dict)) {
            PyDict_Clear(item_dict);
        }
        regist_callback(idx);
        return TRUE;
    } else {
        PyErr_MessageBox();
        if(PySequence_DelItem(g_startup_list, idx) < 0) { //ここで要素の中身もすべて開放してくれる
            PyErr_Clear();
            return TRUE;
        } else {
            // 削除に成功したら上位でループカウンタをプラスしないようにFALSEを返す
            return FALSE;
        }
    }
    PyGILState_Release(gstate);
}

void WINAPI ReloadModuleProc(HWND hWnd, LPARAM lParam)
{
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            if (!reload_module(i)) {
                i--;
            }
        }
    }
    PyGILState_Release(gstate);
    init_startupmodules();   // ここで新規追加を得る
    BKC_OnStart();
    return;
}

void read_ini(void)
{
    char buf[256], *endptr, *endptr2;
    long value1, value2;
    if (GetPrivateProfileString("beckpy", "ConsoleKey", "", buf, sizeof(buf), szIni)) {
        buf[255] = 0;
        value1 = strtoul(buf, &endptr, 16);
        while (*endptr != 0 && *endptr != ',') endptr++;
        if (*endptr == ',') {
            endptr++;
            value2 = strtoul(endptr, &endptr2, 16);
            if (value1 > 0 && value2 >= 0) {
                nKeyConsole = value1;
                nShiftConsole = value2;
            }
        }
    }
    if (GetPrivateProfileString("beckpy", "ReloadKey", "", buf, sizeof(buf), szIni)) {
        buf[255] = 0;
        value1 = strtoul(buf, &endptr, 16);
        while (*endptr != 0 && *endptr != ',') endptr++;
        if (*endptr == ',') {
            endptr++;
            value2 = strtoul(endptr, &endptr2, 16);
            if (value1 > 0 && value2 >= 0) {
                nKeyReload = value1;
                nShiftReload = value2;
            }
        }
    }
}

int init_beckpy(void)
{
    if (initialized) return 0;
    if (PyImport_AppendInittab("bka", PyInit_BeckyAPI) == -1) {
        return 1;
    }
    initialized = TRUE;
    read_ini();
    Py_Initialize();
    main_thread_state = PyEval_SaveThread();
    PyGILState_STATE gstate = PyGILState_Ensure();
    if (!g_startup_list) {
        g_startup_list = PyList_New(0);
        if (!g_startup_list) return 1;
    }
    if (!g_callback_list) {
        g_callback_list = PyList_New(0);
        if (!g_callback_list) return 1;
    }
    if (!g_uicallback_list) {
        g_uicallback_list = PyList_New(0);
        if (!g_uicallback_list) return 1;
    }
    PyObject* code = Py_CompileString(
        "import os, sys, re, bka\n"
        // Python32bit版のライブラリをimportできるようにpath追加
        "for path in sys.path:\n"
        "    m = re.search(r\"(^.+Python\\d+\\-32)\", path)\n"
        "    if m:\n"
        "        if m.group(1) not in sys.path:\n"
        "            sys.path.append(m.group(1))\n"
        "        if m.group(1) + \"\\Lib\\site-packages\" not in sys.path:\n"
        "            sys.path.append(m.group(1) + \"\\Lib\\site-packages\")\n"
        "        break\n"
        // メールディレクトリ\PlugIns\beckpyもpathに追加
        "dir = os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy')\n"
        "if dir not in sys.path:\n"
        "    sys.path.append(dir)\n"
        // メールディレクトリ\PlugIns\beckpyとbkstartupがなかったら作成
        "dir = os.path.join(dir, 'bkstartup')\n"
        "os.makedirs(dir, exist_ok=True)\n",
        "<string>", Py_file_input
    );
    if (code != NULL) {
        PyObject* main_module = PyImport_AddModule("__main__");
        PyObject* global_dict = PyModule_GetDict(main_module);
        PyObject* result = PyEval_EvalCode(code, global_dict, global_dict);
        Py_XDECREF(result);
        Py_DECREF(code);
    }
    PyGILState_Release(gstate);
    return init_startupmodules();
}

/////////////////////////////////////////////////////////////////////////////
// DLL entry point
BOOL APIENTRY DllMain(HANDLE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    g_hInstance = (HINSTANCE)hModule;
    switch (ul_reason_for_call)
    {
        case DLL_PROCESS_ATTACH:
            {
                if (!bka.InitAPI()) {
                    return FALSE;
                }
                bkamutex = CreateMutex(NULL, FALSE, BKAMUTEXNAME);
                if (bkamutex == NULL) {
                    return FALSE;
                }
                strncpy(szIni, bka.GetDataFolder(), sizeof(szIni) - 1);
                strncat(szIni, "PlugIns\\beckpy\\beckpy.ini", sizeof(szIni) - strlen(szIni) - 1);
            }
            break;
        case DLL_THREAD_ATTACH:
            break;
        case DLL_THREAD_DETACH:
            break;
        case DLL_PROCESS_DETACH:
            {
                if (bkamutex) {
                    ReleaseMutex(bkamutex);
                    bkamutex = NULL;
                }
            }
            break;
    }
    return TRUE;
}

static unsigned long g_console_tid = 0; // console スレッドの PyThreadState_GetIdent()
BOOL WINAPI console_ctrl_handler(DWORD ctrl_type) {
    if (ctrl_type == CTRL_C_EVENT) {
        PyErr_SetInterruptEx(SIGINT); // メインスレッド側の SIGINT を発火
        if (g_console_tid != 0) {
            PyGILState_STATE gstate = PyGILState_Ensure();
            PyThreadState_SetAsyncExc(g_console_tid, PyExc_KeyboardInterrupt);
            PyGILState_Release(gstate);
        }
        return TRUE; // ここで消費し、ホスト終了を防ぐ
    }
    return FALSE;
}

DWORD WINAPI ConsoleThread(LPVOID lpParam)
{
    if (!AllocConsole()) { return 1; }
    hwndcon = GetConsoleWindow();
    if (hwndcon) {
        HMENU hMenu = GetSystemMenu(hwndcon, FALSE);
        if (hMenu) {
            DeleteMenu(hMenu, SC_CLOSE, MF_BYCOMMAND);
        }
    }
    SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
    PyGILState_STATE gstate = PyGILState_Ensure();
    g_console_tid = PyThread_get_thread_ident();
    FILE *fp_in, *fp_out, *fp_err;
    freopen_s(&fp_in,  "CONIN$",  "r", stdin);
    freopen_s(&fp_out, "CONOUT$", "w", stdout);
    freopen_s(&fp_err, "CONOUT$", "w", stderr);
    PyObject* code = Py_CompileString(
        "import sys, code\n"
        "_orig_in, _orig_out, _orig_err = sys.stdin, sys.stdout, sys.stderr\n"
        "sys.stdin = open('CONIN$', 'r')\n"
        "sys.stdout = open('CONOUT$', 'w')\n"
        "sys.stderr = open('CONOUT$', 'w')\n"
        "try:\n"
        "    con = code.InteractiveConsole()\n"
        "    con.push(\"import os, bka, sys, runpy\")\n"
        "    con.push(\"os.chdir(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy'))\")\n"
        "    con.push(\"def runscript(scriptfile: str):\")\n"
        "    con.push(\"    _ = runpy.run_path(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy', os.path.basename(scriptfile)), run_name=os.path.splitext(os.path.basename(scriptfile))[0])\")\n"
        "    con.push(\"\")\n"
        "    con.interact(banner='Becky! Internet Mail Version '+bka.GetVersion()+'\\nPython '+sys.version+'\\nWelcome to beckpy ver." BECKPY_VERSION " console. Type exit() or Ctrl-Z to close.')\n"
        "except SystemExit:\n"
        "    pass\n"
        "finally:\n"
        "    sys.stdin.close()\n"
        "    sys.stdout.close()\n"
        "    sys.stderr.close()\n"
        "    sys.stdin, sys.stdout, sys.stderr = _orig_in, _orig_out, _orig_err\n",
        "<string>", Py_file_input
    );
    if (code != NULL) {
        PyObject* main_module = PyImport_AddModule("__main__");
        PyObject* global_dict = PyModule_GetDict(main_module);
        PyObject* result = PyEval_EvalCode(code, global_dict, global_dict);
        Py_XDECREF(result);
        Py_DECREF(code);
    }
    freopen_s(&fp_in,  "NUL", "r", stdin);
    freopen_s(&fp_out, "NUL", "w", stdout);
    freopen_s(&fp_err, "NUL", "w", stderr);
    PyGILState_Release(gstate);
    SetConsoleCtrlHandler(console_ctrl_handler, FALSE);
    FreeConsole();
    return 0;
}

void WINAPI ConsoleProc(HWND hWnd, LPARAM lParam)
{
    if (thCon) {
        if (WaitForSingleObject(thCon, 0) != WAIT_OBJECT_0) {
            ShowWindow(hwndcon, SW_RESTORE);
            SetForegroundWindow(hwndcon);
            return;
        }
        CloseHandle(thCon);
    }
    thCon = CreateThread(NULL, 0, ConsoleThread, NULL, 0, &thConId);
    if(thCon == NULL) {
        MessageBox(0, "Error", "Error", MB_OK);
        return;
    }
    return;
}

