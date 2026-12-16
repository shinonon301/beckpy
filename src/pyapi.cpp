////////////////////////////////////////////////////////////////////////////////////
// beckpy (Python Plugin for Becky! Internet Mail)
//
// Python API
//
//   shinonon 2026/12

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

HANDLE bkamutex;
PyObject* g_callback_list = NULL;
PyObject* g_uicallback_list = NULL;

void PyErr_MessageBox(void) {
    if (!PyErr_Occurred()) return;

    PyObject *ptype, *pvalue, *ptraceback;
    // エラー情報を取得（この時点でエラー状態はクリアされる）
    PyErr_Fetch(&ptype, &pvalue, &ptraceback);
    PyErr_NormalizeException(&ptype, &pvalue, &ptraceback);

    PyObject *tb_module = PyImport_ImportModule("traceback");
    if (tb_module != NULL) {
        // traceback.format_exception(ptype, pvalue, ptraceback) を呼ぶ
        PyObject *format_func = PyObject_GetAttrString(tb_module, "format_exception");
        PyObject *list = PyObject_CallFunctionObjArgs(
            format_func,
            ptype ? ptype : Py_None,
            pvalue ? pvalue : Py_None,
            ptraceback ? ptraceback : Py_None,
            NULL
        );

        if (list != NULL) {
            // リストの文字列を結合
            PyObject *empty_str = PyUnicode_FromString("");
            PyObject *err_str = PyUnicode_Join(empty_str, list);
            
            if (err_str != NULL) {
                Py_ssize_t size = 0;
                wchar_t* wmsg = PyUnicode_AsWideCharString(err_str, &size);
                PyObject *bytesobj = PyUnicode_AsEncodedString(err_str, "cp932", "ignore");
                if (bytesobj) {
                    char *sjis = NULL;
                    Py_ssize_t size = 0;
                    if (PyBytes_AsStringAndSize(bytesobj, &sjis, &size) >= 0) {
                        Py_BEGIN_ALLOW_THREADS
                        MessageBoxA(0, sjis, "beckpy", MB_OK | MB_ICONEXCLAMATION);
                        Py_END_ALLOW_THREADS
                    }
                    Py_DECREF(bytesobj);
                }
                Py_DECREF(err_str);
            }
            Py_DECREF(empty_str);
            Py_DECREF(list);
        }
        Py_XDECREF(format_func);
        Py_DECREF(tb_module);
    }

    Py_XDECREF(ptype);
    Py_XDECREF(pvalue);
    Py_XDECREF(ptraceback);
}

static PyObject* py_messagebox(PyObject* self, PyObject* args) {
    HWND hwnd;
    PyObject* res = NULL;
    PyObject* msg;
    PyObject* caption;
    int cmd;
    if (PyArg_ParseTuple(args, "iOOi", &hwnd, &msg, &caption, &cmd)) {
        Py_ssize_t size = 0;
        wchar_t* wmsg = PyUnicode_AsWideCharString(msg, &size);
        wchar_t* wcaption = PyUnicode_AsWideCharString(caption, &size);        
        int result;
        Py_BEGIN_ALLOW_THREADS
        result = MessageBoxW(hwnd, (LPCWSTR)wmsg, (LPCWSTR)wcaption, cmd);
        Py_END_ALLOW_THREADS
        PyMem_Free(wmsg);
        PyMem_Free(wcaption);
        res = PyLong_FromLong(result);
    }
    return res;
}

static PyObject* py_getversion(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetVersion();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getdatafolder(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetDataFolder();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_command(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        const char* cmd;
        if (PyArg_ParseTuple(args, "is", &hwnd, &cmd)) {
            Py_BEGIN_ALLOW_THREADS
            bka.Command(hwnd, cmd);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_False);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getwindowhandles(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwmain, hwtree, hwlist, hwview;
        long result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetWindowHandles(&hwmain, &hwtree, &hwlist, &hwview);
        Py_END_ALLOW_THREADS
        if (result) {
            res = Py_BuildValue("(iiii)", hwmain, hwtree, hwlist, hwview);
        } else {
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_gettempfolder(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetTempFolder();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_gettempfilename(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* type = "tmp";
        if (PyArg_ParseTuple(args, "|s", &type)) {
            LPCSTR result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.GetTempFileName(type);
            Py_END_ALLOW_THREADS
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setmessagetext(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        const char* msg;
        if (PyArg_ParseTuple(args, "is", &hwnd, &msg)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(msg, FALSE);
            bka.SetMessageText(hwnd, sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_connect(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        BOOL b = TRUE;
        if (PyArg_ParseTuple(args, "|b", &b)) {
            int result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.Connect(b);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getcurrentmailbox(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetCurrentMailBox();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setcurrentmailbox(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailbox;
        if (PyArg_ParseTuple(args, "s", &mailbox)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailbox ? mailbox : "", FALSE);
            bka.SetCurrentMailBox(sjis ? sjis : "");
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getcurrentfolder(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetCurrentFolder();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setcurrentfolder(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* folder;
        if (PyArg_ParseTuple(args, "s", &folder)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(folder, FALSE);
            bka.SetCurrentFolder(sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getfolderdisplayname(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* folder;
        if (PyArg_ParseTuple(args, "s", &folder)) {
            LPCSTR result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(folder, FALSE);
            result = bka.GetFolderDisplayName(sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getcurrentmail(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetCurrentMail();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setcurrentmail(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            bka.SetCurrentMail(sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getnextmail(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        int n;
        bool selected;
        if (PyArg_ParseTuple(args, "ib", &n, &selected)) {
            char szMailID[LENMAILID];
            Py_BEGIN_ALLOW_THREADS
            n = bka.GetNextMail(n, szMailID, sizeof(szMailID), selected);
            Py_END_ALLOW_THREADS
            PyObject* py_str = PyUnicode_Decode(szMailID ? szMailID : "", szMailID ? strlen(szMailID) : 0, "cp932", "ignore");
            res = Py_BuildValue("(iN)", n, py_str);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setsel(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        bool selected;
        if (PyArg_ParseTuple(args, "sb", &mailid, &selected)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            bka.SetSel(sjis, selected);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_appendmessage(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* folid;
        const char* msg;
        if (PyArg_ParseTuple(args, "sy", &folid, &msg)) {
            int result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(folid, FALSE);
            result = bka.AppendMessage(sjis, msg);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_nextunread(PyObject* self, PyObject* args) {
    if (!bka.NextUnread) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        bool bBackScroll = FALSE, bGoNext = FALSE;
        if (PyArg_ParseTuple(args, "|bb", &bBackScroll, &bGoNext)) {
            int result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.NextUnread(bBackScroll, bGoNext);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_movemessages(PyObject* self, PyObject* args) {
    if (!bka.MoveMessages) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* folid;
        const char* mailids;
        bool bcopy = FALSE;
        if (PyArg_ParseTuple(args, "ss|b", &folid, &mailids, &bcopy)) {
            int result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis0 = bka.UTF_8(folid, FALSE);
            char* sjis1 = bka.UTF_8(mailids, FALSE);
            result = bka.MoveMessages(sjis0, sjis1, bcopy);
            bka.Free(sjis0);
            bka.Free(sjis1);
            Py_END_ALLOW_THREADS
            res = PyLong_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_moveselectedmessages(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* folid;
        bool bcopy = FALSE;
        if (PyArg_ParseTuple(args, "s|b", &folid, &bcopy)) {
            int result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(folid, FALSE);
            result = bka.MoveSelectedMessages(sjis, bcopy);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getstatus(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            unsigned long result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.GetStatus(sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyLong_FromUnsignedLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setstatus(PyObject* self, PyObject* args) {
    if (!bka.SetStatus) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        DWORD dwset = 0, dwreset = 0;
        if (PyArg_ParseTuple(args, "s|kk", &mailid, &dwset, &dwreset)) {
            unsigned long result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.SetStatus(sjis, dwset, dwreset);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyLong_FromUnsignedLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_processmail(PyObject* self, PyObject* args) {
    if (!bka.ProcessMail) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        int action;
        const char* param;
        if (PyArg_ParseTuple(args, "sis", &mailid, &action, &param)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            char* sjis1 = bka.UTF_8(param, FALSE);
            bka.ProcessMail(sjis, action, sjis1);
            if (sjis) bka.Free(sjis);
            if (sjis1) bka.Free(sjis1);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getcharset(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            char charset[LENCHARSET];
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            codepage = bka.GetCharSet(strlen(sjis) ? sjis : NULL, charset, sizeof(charset));
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            PyObject* py_str = PyUnicode_Decode(charset ? charset : "", charset ? strlen(charset) : 0, "cp932", "ignore");
            res = Py_BuildValue("(iN)", codepage, py_str);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getsource(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            char* result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.GetSource(strlen(sjis) ? sjis : NULL);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(result ? result : "", result ? strlen(result) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(result);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setsource(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        const char* source;
        if (PyArg_ParseTuple(args, "sy", &mailid, &source)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            bka.SetSource(strlen(sjis) ? sjis : NULL, source);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getsize(PyObject* self, PyObject* args) {
    if (!bka.GetSize) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            unsigned long result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.GetSize(strlen(sjis) ? sjis : NULL);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyLong_FromUnsignedLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            char* result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.GetHeader(strlen(sjis) ? sjis : NULL);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
            Py_BEGIN_ALLOW_THREADS
            bka.Free(result);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getspecifiedheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        if(!bka.GetSpecifiedHeaderW) {
            const char* header;
            if (PyArg_ParseTuple(args, "s", &header)) {
                char data[LENHEADER];
                Py_BEGIN_ALLOW_THREADS
                char* sjis = bka.UTF_8(header, FALSE);
                bka.GetSpecifiedHeader(sjis, data, sizeof(data));
                if (sjis) bka.Free(sjis);
                Py_END_ALLOW_THREADS
                res = PyUnicode_Decode(data ? data : "", strlen(data), "cp932", "ignore");
            }
        } else {
            const char* header;
            if (PyArg_ParseTuple(args, "s", &header)) {
                LPWSTR body;
                Py_BEGIN_ALLOW_THREADS
                char* sjis = bka.UTF_8(header, FALSE);
                body = bka.GetSpecifiedHeaderW(sjis);
                if (sjis) bka.Free(sjis);
                Py_END_ALLOW_THREADS
                res = PyUnicode_FromWideChar(body ? body : L"", -1);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setspecifiedheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* header;
        PyObject* data;
        if (PyArg_ParseTuple(args, "sO", &header, &data)) {
            char* sjis;
            char charset[LENCHARSET];
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            sjis = bka.UTF_8(header, FALSE);
            codepage = bka.GetCharSet(bka.GetCurrentMail(), charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_data = PyUnicode_EncodeCodePage(codepage, data, "ignore");
            if (py_data) {
                char* encdata = PyBytes_AsString(py_data);
                Py_BEGIN_ALLOW_THREADS
                bka.SetSpecifiedHeader(sjis, encdata);
                if (sjis) bka.Free(sjis);
                Py_END_ALLOW_THREADS
                Py_DECREF(py_data);
                res = Py_NewRef(Py_None);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_gettext(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        if(!bka.GetTextW) {
            char mime[LENCHARSET];
            char* body;
            char charset[LENCHARSET];
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            body = bka.GetText(mime, sizeof(mime));
            codepage = bka.GetCharSet(bka.GetCurrentMail(), charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_mime = PyUnicode_DecodeCodePageStateful(codepage, mime ? mime : "", mime ? strlen(mime) : 0, "ignore", NULL);
            PyObject* py_body = PyUnicode_DecodeCodePageStateful(codepage, body ? body : "", body ? strlen(body) : 0, "ignore", NULL);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(body);
            Py_END_ALLOW_THREADS
            res = Py_BuildValue("(NN)", py_body, py_mime);
        } else {
            char mime[LENCHARSET];
            char charset[LENCHARSET];
            LPWSTR body;
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            body = bka.GetTextW(mime, sizeof(mime));
            codepage = bka.GetCharSet(bka.GetCurrentMail(), charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_mime = PyUnicode_DecodeCodePageStateful(codepage, mime ? mime : "", mime ? strlen(mime) : 0, "ignore", NULL);
            PyObject* py_body = PyUnicode_FromWideChar(body ? body : L"", -1);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(body);
            Py_END_ALLOW_THREADS
            res = Py_BuildValue("(NN)", py_body, py_mime);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_settext(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        if(!bka.SetTextW) {
            int ntype;
            PyObject* body;
            if (PyArg_ParseTuple(args, "iO", &ntype, &body)) {
                char charset[LENCHARSET];
                int codepage;
                Py_BEGIN_ALLOW_THREADS
                codepage = bka.GetCharSet(bka.GetCurrentMail(), charset, sizeof(charset));
                Py_END_ALLOW_THREADS
                PyObject* py_body = PyUnicode_EncodeCodePage(codepage, body, "ignore");
                if (py_body) {
                    char* encbody = PyBytes_AsString(py_body);
                    Py_BEGIN_ALLOW_THREADS
                    bka.SetText(ntype, encbody);
                    Py_END_ALLOW_THREADS
                    Py_DECREF(py_body);
                    res = Py_NewRef(Py_None);
                }
            }
        } else {
            int ntype;
            PyObject* body;
            if (PyArg_ParseTuple(args, "iO", &ntype, &body)) {
                Py_ssize_t size = 0;
                wchar_t* text = PyUnicode_AsWideCharString(body, &size);
                if(text) {
                    Py_BEGIN_ALLOW_THREADS
                    bka.SetTextW(ntype, text);
                    Py_END_ALLOW_THREADS
                    PyMem_Free(text);
                    res = Py_NewRef(Py_None);
                }
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_composemail(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailto;
        if (PyArg_ParseTuple(args, "s", &mailto)) {
            HWND hwnd;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailto ? mailto : "", FALSE);
            hwnd = bka.ComposeMail(sjis ? sjis : "");
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyLong_FromUnsignedLong((unsigned long)hwnd);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compgetcharset(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        if (PyArg_ParseTuple(args, "k", &hwnd)) {
            char charset[LENCHARSET];
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            codepage = bka.CompGetCharSet(hwnd, charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_str = PyUnicode_Decode(charset ? charset : "", charset ? strlen(charset) : 0, "cp932", "ignore");
            res = Py_BuildValue("(iN)", codepage, py_str);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compgetsource(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        if (PyArg_ParseTuple(args, "k", &hwnd)) {
            char* result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.CompGetSource(hwnd);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(result ? result : "", result ? strlen(result) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(result);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compsetsource(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        const char* source;
        if (PyArg_ParseTuple(args, "ky", &hwnd, &source)) {
            Py_BEGIN_ALLOW_THREADS
            bka.CompSetSource(hwnd, source);    // なぜか落ちる
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compgetheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        if (PyArg_ParseTuple(args, "k", &hwnd)) {
            char* result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.CompGetHeader(hwnd);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(result ? result : "", result ? strlen(result) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(result);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compgetspecifiedheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        const char* header;
        if (PyArg_ParseTuple(args, "ks", &hwnd, &header)) {
            char data[LENHEADER];
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(header, FALSE);
            bka.CompGetSpecifiedHeader(hwnd, sjis, data, sizeof(data));
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyUnicode_Decode(data ? data : "", data ? strlen(data) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compsetspecifiedheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        const char* header;
        PyObject* data;
        if (PyArg_ParseTuple(args, "ksO", &hwnd, &header, &data)) {
            char* sjis;
            char charset[LENCHARSET];
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            sjis = bka.UTF_8(header, FALSE);
            codepage = bka.CompGetCharSet(hwnd, charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_data = PyUnicode_EncodeCodePage(codepage, data, "ignore");
            if (py_data) {
                char* encdata = PyBytes_AsString(py_data);
                Py_BEGIN_ALLOW_THREADS
                bka.CompSetSpecifiedHeader(hwnd, sjis, encdata);
                if (sjis) bka.Free(sjis);
                Py_END_ALLOW_THREADS
                Py_DECREF(py_data);
                res = Py_NewRef(Py_None);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compgettext(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        if (PyArg_ParseTuple(args, "k", &hwnd)) {
            char mime[LENCHARSET];
            char charset[LENCHARSET];
            char* body;
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            body = bka.CompGetText(hwnd, mime, sizeof(mime));
            codepage = bka.CompGetCharSet(hwnd, charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_mime = PyUnicode_DecodeCodePageStateful(codepage, mime ? mime : "", mime ? strlen(mime) : 0, "ignore", NULL);
            PyObject* py_body = PyUnicode_DecodeCodePageStateful(codepage, body ? body : "", body ? strlen(body) : 0, "ignore", NULL);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(body);
            Py_END_ALLOW_THREADS
            res = Py_BuildValue("(NN)", py_body, py_mime);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compsettext(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        int ntype;
        PyObject* body;
        if (PyArg_ParseTuple(args, "kiO", &hwnd, &ntype, &body)) {
            char charset[LENCHARSET];
            int codepage;
            Py_BEGIN_ALLOW_THREADS
            codepage = bka.CompGetCharSet(hwnd, charset, sizeof(charset));
            Py_END_ALLOW_THREADS
            PyObject* py_body = PyUnicode_EncodeCodePage(codepage, body, "ignore");
            if (py_body) {
                char* encbody = PyBytes_AsString(py_body);
                Py_BEGIN_ALLOW_THREADS
                bka.CompSetText(hwnd, ntype, encbody);
                Py_END_ALLOW_THREADS
                Py_DECREF(py_body);
                res = Py_NewRef(Py_None);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compattachfile(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        const char* filename;
        const char* mime;
        if (PyArg_ParseTuple(args, "kss", &hwnd, &filename, &mime)) {
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(filename, FALSE);
            char* sjis1 = bka.UTF_8(mime, FALSE);
            bka.CompAttachFile(hwnd, sjis, strlen(sjis1) ? sjis1 : NULL);
            Py_END_ALLOW_THREADS
            res = Py_NewRef(Py_None);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_iso2022jp(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.ISO_2022_JP(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_iso2022kr(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.ISO_2022_KR(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_hzgb2312(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.HZ_GB2312(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_iso88592(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.ISO_8859_2(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_eucjp(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.EUC_JP(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_utf7(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.UTF_7(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_utf8(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* src;
        bool benc;
        if (PyArg_ParseTuple(args, "yb", &src, &benc)) {
            char* dst;
            Py_BEGIN_ALLOW_THREADS
            dst = bka.UTF_8(src, benc);
            Py_END_ALLOW_THREADS
            res = PyBytes_FromStringAndSize(dst ? dst : "", dst ? strlen(dst) : 0);
            Py_BEGIN_ALLOW_THREADS
            bka.Free(dst);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_b64convert(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* outfile;
        const char* infile;
        bool benc;
        if (PyArg_ParseTuple(args, "ssb", &outfile, &infile, &benc)) {
            long result;
            Py_BEGIN_ALLOW_THREADS
            char* outsjis = bka.UTF_8(outfile, FALSE);
            char* insjis = bka.UTF_8(outfile, FALSE);
            result = bka.B64Convert(outsjis, insjis, benc);
            bka.Free(outsjis);
            bka.Free(insjis);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_qpconvert(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* outfile;
        const char* infile;
        bool benc;
        if (PyArg_ParseTuple(args, "ssb", &outfile, &infile, &benc)) {
            long result;
            Py_BEGIN_ALLOW_THREADS
            char* outsjis = bka.UTF_8(outfile, FALSE);
            char* insjis = bka.UTF_8(outfile, FALSE);
            result = bka.QPConvert(outsjis, insjis, benc);
            bka.Free(outsjis);
            bka.Free(insjis);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_mimeheader(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* str;
        const char* charset;
        bool benc;
        if (PyArg_ParseTuple(args, "ysb", &str, &charset, &benc)) {
            if (benc) {
                char* out;
                Py_BEGIN_ALLOW_THREADS
                char* sjischarset = bka.UTF_8(charset, FALSE);
                out = bka.MIMEHeader(str, sjischarset, 0, benc);
                bka.Free(sjischarset);
                Py_END_ALLOW_THREADS
                res = PyUnicode_Decode(out ? out : "", out ? strlen(out) : 0, "cp932", "ignore");
                Py_BEGIN_ALLOW_THREADS
                bka.Free(out);
                Py_END_ALLOW_THREADS
            } else {
                char sjischarset[LENCHARSET];
                char* out;
                Py_BEGIN_ALLOW_THREADS
                out = bka.MIMEHeader(str, sjischarset, sizeof(sjischarset), benc);
                Py_END_ALLOW_THREADS
                PyObject* py_out = PyUnicode_Decode(out ? out : "", out ? strlen(out) : 0, "cp932", "ignore");
                PyObject* py_charset = PyUnicode_Decode(sjischarset ? sjischarset : "", sjischarset ? strlen(sjischarset) : 0, "cp932", "ignore");
                Py_BEGIN_ALLOW_THREADS
                bka.Free(out);
                Py_END_ALLOW_THREADS
                res = Py_BuildValue("(NN)", py_out, py_charset);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_serializercpts(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* adrs;
        if (PyArg_ParseTuple(args, "s", &adrs)) {
            char* result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(adrs, FALSE);
            result = bka.SerializeRcpts(sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
            Py_BEGIN_ALLOW_THREADS
            if (result) bka.Free(result);
            Py_END_ALLOW_THREADS
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getuilanguage(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    if (!bka.GetUILanguage) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        LPCSTR result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetUILanguage();
        Py_END_ALLOW_THREADS
        if (result) {
            res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getdpi(PyObject* self, PyObject* args) {
    if (!bka.GetDpi) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd = 0;
        if (PyArg_ParseTuple(args, "|i", &hwnd)) {
            int result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.GetDpi(hwnd);
            Py_END_ALLOW_THREADS
            res = PyLong_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getfolderlist(PyObject* self, PyObject* args) {
    if (!bka.GetFolderListW) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailbox = "";
        if (PyArg_ParseTuple(args, "|s", &mailbox)) {
            LPWSTR result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailbox, FALSE);
            result = bka.GetFolderListW(strlen(sjis) ? sjis : NULL);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyUnicode_FromWideChar(result ? result : L"", -1);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getselectedtext(PyObject* self, PyObject* args) {
    if (!bka.GetSelectedTextW) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd = 0;
        if (PyArg_ParseTuple(args, "|i", &hwnd)) {
            LPWSTR result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.GetSelectedTextW(hwnd);
            Py_END_ALLOW_THREADS
            res = PyUnicode_FromWideChar(result ? result : L"", -1);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getmaillist(PyObject* self, PyObject* args) {
    if (!bka.GetMailListW) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* folid;
        DWORD flag = 0;
        if (PyArg_ParseTuple(args, "s|i", &folid, &flag)) {
            LPWSTR result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(folid, FALSE);
            result = bka.GetMailListW(sjis, flag);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyUnicode_FromWideChar(result ? result : L"", -1);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_selecttext(PyObject* self, PyObject* args) {
    if (!bka.SelectTextW) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        PyObject* py_text;
        int idx = 0;
        int flag = 0;
        if (PyArg_ParseTuple(args, "O|ii", &py_text, &idx, &flag)) {
            Py_ssize_t size = 0;
            wchar_t* text = PyUnicode_AsWideCharString(py_text, &size);
            if(text) {
                long result;
                Py_BEGIN_ALLOW_THREADS
                result = bka.SelectTextW(text, idx, flag);
                Py_END_ALLOW_THREADS
                PyMem_Free(text);
                res = PyBool_FromLong(result);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getselectedmails(PyObject* self, PyObject* Py_UNUSED(ignored)) {
    if (!bka.GetSelectedMails) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        char* result;
        Py_BEGIN_ALLOW_THREADS
        result = bka.GetSelectedMails();
        Py_END_ALLOW_THREADS
        res = PyUnicode_Decode(result ? result : "", result ? strlen(result) : 0, "cp932", "ignore");
        Py_BEGIN_ALLOW_THREADS
        bka.Free(result);
        Py_END_ALLOW_THREADS
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getcolorlabel(PyObject* self, PyObject* args) {
    if (!bka.GetColorLabel) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        if (PyArg_ParseTuple(args, "s", &mailid)) {
            COLORREF col;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            col = bka.GetColorLabel(sjis);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyLong_FromUnsignedLong(col);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setcolorlabel(PyObject* self, PyObject* args) {
    if (!bka.SetColorLabel) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        COLORREF col = 0;
        if (PyArg_ParseTuple(args, "s|i", &mailid, &col)) {
            long result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.SetColorLabel(sjis, col);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_setflag(PyObject* self, PyObject* args) {
    if (!bka.SetFlag) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char* mailid;
        BOOL flag;
        if (PyArg_ParseTuple(args, "si", &mailid, &flag)) {
            long result;
            Py_BEGIN_ALLOW_THREADS
            char* sjis = bka.UTF_8(mailid, FALSE);
            result = bka.SetFlag(sjis, flag);
            if (sjis) bka.Free(sjis);
            Py_END_ALLOW_THREADS
            res = PyBool_FromLong(result);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compgetselectedtext(PyObject* self, PyObject* args) {
    if (!bka.CompGetSelectedTextW) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        if (PyArg_ParseTuple(args, "i", &hwnd)) {
            LPWSTR result;
            Py_BEGIN_ALLOW_THREADS
            result = bka.CompGetSelectedTextW(hwnd);
            Py_END_ALLOW_THREADS
            res = PyUnicode_FromWideChar(result ? result : L"", -1);
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_compreplaceselection(PyObject* self, PyObject* args) {
    if (!bka.CompReplaceSelectionW) {
        PyErr_SetNone(PyExc_NotImplementedError);
        return NULL;
    }
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        HWND hwnd;
        PyObject* py_text;
        DWORD flag;
        if (PyArg_ParseTuple(args, "iOi", &hwnd, &py_text, &flag)) {
            Py_ssize_t size = 0;
            wchar_t* text = PyUnicode_AsWideCharString(py_text, &size);
            if(text) {
                long result;
                Py_BEGIN_ALLOW_THREADS
                result = bka.CompReplaceSelectionW(hwnd, text, flag);
                Py_END_ALLOW_THREADS
                PyMem_Free(text);
                res = PyBool_FromLong(result);
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* on_callback_destroyed(PyObject* self, PyObject* weakref) {
    if (g_callback_list && PyList_Check(g_callback_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_callback_list); i++) {
            PyObject* entry = PyList_GetItem(g_callback_list, i); // 借りた参照 (タプル)
            PyObject* item_weakref = PyTuple_GetItem(entry, 0);   // 借りた参照 (weakref)
            // ポインタ比較、または Python の == 比較で一致するエントリを探す
            if (item_weakref == weakref || PyObject_RichCompareBool(item_weakref, weakref, Py_EQ) == 1) {
                // タプルごとリストから削除（中の weakref, args も自動で DECREF される）
                PySequence_DelItem(g_callback_list, i);
                i--;
            }
        }
    }
    Py_RETURN_NONE;
}

static PyMethodDef destroy_cb_def = {
    "on_callback_destroyed", on_callback_destroyed, METH_O, NULL
};

static PyObject* py_registercommand(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        const char *comment;
        int target;
        PyObject *py_func = NULL;
        if (PyArg_ParseTuple(args, "siO", &comment, &target, &py_func)) {
            while(1) {
                if (!PyCallable_Check(py_func)) {
                    PyErr_SetString(PyExc_TypeError, "function is not callable");
                    break;
                }
                PyObject* destroy_cb = PyCFunction_New(&destroy_cb_def, NULL);
                if (!destroy_cb) break;
                PyObject* weakref = PyWeakref_NewRef(py_func, destroy_cb);
                Py_DECREF(destroy_cb);
                if (!weakref) break;
                unsigned long result = 0;
                
                if (g_callback_list && PyList_Check(g_callback_list)) {
                    for (Py_ssize_t i = 0; i < PyList_Size(g_callback_list); i++) {
                        PyObject* entry = PyList_GetItem(g_callback_list, i); // 借りた参照 (タプル)
                        PyObject* item_weakref;
                        const char* item_comment;
                        int item_target, item_id;
                        if(PyArg_ParseTuple(entry, "Osii", &item_weakref, &item_comment, &item_target, &item_id)) {
                            // ポインタ比較、または Python の == 比較で一致するエントリを探す
                            if ((item_weakref == weakref || PyObject_RichCompareBool(item_weakref, weakref, Py_EQ) == 1) && target == item_target && strcmp(item_comment, comment) == 0) {
                                result = item_id;
                                break;
                            }
                        }
                    }
                }
                if(result > 0) {
                    Py_DECREF(weakref);
                } else {
                    Py_BEGIN_ALLOW_THREADS
                    char* sjis = bka.UTF_8(comment, FALSE);
                    result = bka.RegisterCommand(sjis, target, CmdCallback) & 0xffff;
                    bka.Free(sjis);
                    Py_END_ALLOW_THREADS
                    
                    PyObject *entry = Py_BuildValue("(Osii)", weakref,
                        comment, target, result);
                    Py_DECREF(weakref); // タプルに所有権が移ったためローカルの参照を解放
                    if (!entry) break;
                    // リストに追加
                    if (PyList_Append(g_callback_list, entry) < 0) {
                        Py_DECREF(entry);
                        break;
                    }
                    Py_DECREF(entry); // リストに所有権が移ったため解放
                }
                res = PyLong_FromUnsignedLong(result);
                break;
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* on_uicallback_destroyed(PyObject* self, PyObject* weakref) {
    if (g_uicallback_list && PyList_Check(g_uicallback_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_uicallback_list); i++) {
            PyObject* entry = PyList_GetItem(g_uicallback_list, i); // 借りた参照 (タプル)
            PyObject* item_weakref = PyTuple_GetItem(entry, 0);   // 借りた参照 (weakref)
            // ポインタ比較、または Python の == 比較で一致するエントリを探す
            if (item_weakref == weakref || PyObject_RichCompareBool(item_weakref, weakref, Py_EQ) == 1) {
                // タプルごとリストから削除（中の weakref, args も自動で DECREF される）
                PySequence_DelItem(g_uicallback_list, i);
                i--;
            }
        }
    }
    Py_RETURN_NONE;
}

static PyMethodDef destroy_uicb_def = {
    "on_uicallback_destroyed", on_uicallback_destroyed, METH_O, NULL
};

static PyObject* py_registeruicallback(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    if (WaitForSingleObject(bkamutex, BKAMUTEXMS) == WAIT_OBJECT_0) {
        int id;
        PyObject *py_func = NULL;
        if (PyArg_ParseTuple(args, "iO", &id, &py_func)) {
            while(1) {
                if (!PyCallable_Check(py_func)) {
                    PyErr_SetString(PyExc_TypeError, "function is not callable");
                    break;
                }
                PyObject* destroy_cb = PyCFunction_New(&destroy_cb_def, NULL);
                if (!destroy_cb) break;
                PyObject* weakref = PyWeakref_NewRef(py_func, destroy_cb);
                Py_DECREF(destroy_cb);
                if (!weakref) break;
                unsigned long result;
                Py_BEGIN_ALLOW_THREADS
                result = bka.RegisterUICallback(id, UICallback);
                Py_END_ALLOW_THREADS
                PyObject *entry = Py_BuildValue("(Oi)", weakref, result);
                if (g_uicallback_list && PyList_Check(g_uicallback_list)) {
                    Py_ssize_t len = PyList_Size(g_uicallback_list);
                    for (Py_ssize_t i = 0; i < len; i++) {
                        PyObject* entry = PyList_GetItem(g_uicallback_list, i); // 借りた参照 (タプル)
                        PyObject* item_weakref;
                        int item_id;
                        if(PyArg_ParseTuple(entry, "Oi", &item_weakref, &item_id)) {
                            // ポインタ比較、または Python の == 比較で一致するエントリを探す
                            if ((item_weakref == weakref || PyObject_RichCompareBool(item_weakref, weakref, Py_EQ) == 1) && result == item_id) {
                                // タプルごとリストから削除（中の weakref, args も自動で DECREF される）
                                PySequence_DelItem(g_uicallback_list, i);
                                break;
                            }
                        }
                    }
                }
                Py_DECREF(weakref); // タプルに所有権が移ったためローカルの参照を解放
                if (!entry) break;
                // リストに追加
                if (PyList_Append(g_uicallback_list, entry) < 0) {
                    Py_DECREF(entry);
                    break;
                }
                Py_DECREF(entry); // リストに所有権が移ったため解放
                res = PyLong_FromUnsignedLong(result);
                break;
            }
        }
        ReleaseMutex(bkamutex);
    } else {
        BKAMUTEXERR;
    }
    return res;
}

static PyObject* py_getstartup(PyObject* self, PyObject* args) {
    PyObject* res = PyDict_New();
    if (g_startup_list && PyList_Check(g_startup_list)) {
        for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
            PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
            PyObject* name = PyTuple_GetItem(entry, 1); // 借りた参照
            PyObject* dict = PyTuple_GetItem(entry, 3); // 借りた参照
            PyObject* list = PyList_New(0);
            Py_ssize_t j = 0;
            PyObject *key, *value;
            if(dict && PyDict_Check(dict)) {
                while (PyDict_Next(dict, &j, &key, &value)) {
                    PyObject *py_str = Py_NewRef(key);
                    if(py_str) {
                        PyList_Append(list, py_str);
                        Py_DECREF(py_str);
                    }
                }
            }
            PyObject *py_name = Py_NewRef(name);
            if(py_name) {
                PyDict_SetItem(res, py_name, list);
                Py_DECREF(py_name);
            }
            Py_DECREF(list);
        }
    }
    return res;
}

extern bool reload_module(int idx);
static PyObject* py_reloadstartup(PyObject* self, PyObject* args) {
    PyObject* res = NULL;
    const char* name = "";
    if (PyArg_ParseTuple(args, "|s", &name)) {
        if(!name || strlen(name) == 0) {
            ReloadModuleProc(0, 0);
            res = PyBool_FromLong(1);
        } else {
            for (Py_ssize_t i = 0; i < PyList_Size(g_startup_list); i++) {
                PyObject* entry = PyList_GetItem(g_startup_list, i); // 借りた参照
                PyObject* pyname = PyTuple_GetItem(entry, 1); // 借りた参照
                Py_ssize_t size = 0;
                const char *s = PyUnicode_AsUTF8AndSize(pyname, &size);
                if(strcmp(name, s) == 0) {
                    res = PyBool_FromLong(reload_module(i));
                    return res;
                }
            }
            res = PyBool_FromLong(0);
        }
    }
    return res;
}

static PyObject* py_getcallback(PyObject* self, PyObject* args) {
    PyObject* res = PyList_New(0);
    if (g_callback_list) {
        // 実行中の要素削除に備えてスナップショットを作成
        PyObject* snapshot = PySequence_List(g_callback_list);
        if (snapshot) {
            Py_ssize_t len = PyList_Size(snapshot);
            for (Py_ssize_t i = 0; i < len; i++) {
                PyObject* entry = PyList_GetItem(snapshot, i);
                PyObject* list = PyList_New(0);
                PyObject* py_comment = Py_NewRef(PyTuple_GetItem(entry, 1));
                PyObject* py_target = Py_NewRef(PyTuple_GetItem(entry, 2));
                PyObject* py_id = Py_NewRef(PyTuple_GetItem(entry, 3));
                PyList_Append(list, py_id);
                Py_DECREF(py_id);
                PyList_Append(list, py_target);
                Py_DECREF(py_target);
                PyList_Append(list, py_comment);
                Py_DECREF(py_comment);
                PyList_Append(res, list);
                Py_DECREF(list);
            }
            Py_DECREF(snapshot);
        }
    }
    return res;
}

static PyObject* py_getuicallback(PyObject* self, PyObject* args) {
    PyObject* res = PyList_New(0);
    if (g_uicallback_list) {
        // 実行中の要素削除に備えてスナップショットを作成
        PyObject* snapshot = PySequence_List(g_uicallback_list);
        if (snapshot) {
            Py_ssize_t len = PyList_Size(snapshot);
            for (Py_ssize_t i = 0; i < len; i++) {
                PyObject* entry = PyList_GetItem(snapshot, i);
                PyObject* py_id = Py_NewRef(PyTuple_GetItem(entry, 1));
                PyList_Append(res, py_id);
                Py_DECREF(py_id);
            }
            Py_DECREF(snapshot);
        }
    }
    return res;
}


static PyMethodDef BeckyAPIMethods[] = {
    {"MessageBox", py_messagebox, METH_VARARGS, "beckpy MessageBox"},
    {"GetVersion", py_getversion, METH_VARARGS, "BeckyAPI GetVersion"},
    {"GetDataFolder", py_getdatafolder, METH_VARARGS, "BeckyAPI GetDataFolder"},
    {"Command", py_command, METH_VARARGS, "BeckyAPI Command"},
    {"GetWindowHandles", py_getwindowhandles, METH_VARARGS, "BeckyAPI GetWindowHandles"},
    {"GetTempFolder", py_gettempfolder, METH_VARARGS, "BeckyAPI GetTempFolder"},
    {"GetTempFileName", py_gettempfilename, METH_VARARGS, "BeckyAPI GetTempFileName"},
    {"SetMessageText", py_setmessagetext, METH_VARARGS, "BeckyAPI SetMessageText"},
    {"Connect", py_connect, METH_VARARGS, "BeckyAPI Connect"},
    {"GetCurrentMailBox", py_getcurrentmailbox, METH_VARARGS, "BeckyAPI GetCurrentMailBox"},
    {"SetCurrentMailBox", py_setcurrentmailbox, METH_VARARGS, "BeckyAPI SetCurrentMailBox"},
    {"GetCurrentFolder", py_getcurrentfolder, METH_VARARGS, "BeckyAPI GetCurrentFolder"},
    {"SetCurrentFolder", py_setcurrentfolder, METH_VARARGS, "BeckyAPI SetCurrentFolder"},
    {"GetFolderDisplayName", py_getfolderdisplayname, METH_VARARGS, "BeckyAPI GetFolderDisplayName"},
    {"GetCurrentMail", py_getcurrentmail, METH_VARARGS, "BeckyAPI GetCurrentMail"},
    {"SetCurrentMail", py_setcurrentmail, METH_VARARGS, "BeckyAPI SetCurrentMail"},
    {"GetNextMail", py_getnextmail, METH_VARARGS, "BeckyAPI GetNextMail"},
    {"SetSel", py_setsel, METH_VARARGS, "BeckyAPI SetSel"},
    {"AppendMessage", py_appendmessage, METH_VARARGS, "BeckyAPI AppendMessage"},
    {"NextUnread", py_nextunread, METH_VARARGS, "BeckyAPI NextUnread"},
    {"MoveMessages", py_movemessages, METH_VARARGS, "BeckyAPI MoveMessages"},
    {"MoveSelectedMessages", py_moveselectedmessages, METH_VARARGS, "BeckyAPI MoveSelectedMessages"},
    {"GetStatus", py_getstatus, METH_VARARGS, "BeckyAPI GetStatus"},
    {"SetStatus", py_setstatus, METH_VARARGS, "BeckyAPI SetStatus"},
    {"ProcessMail", py_processmail, METH_VARARGS, "BeckyAPI ProcessMail"},
    {"GetCharSet", py_getcharset, METH_VARARGS, "BeckyAPI GetCharSet"},
    {"GetSource", py_getsource, METH_VARARGS, "BeckyAPI GetSource"},
    {"SetSource", py_setsource, METH_VARARGS, "BeckyAPI SetSource"},
    {"GetSize", py_getsize, METH_VARARGS, "BeckyAPI GetSize"},
    {"GetHeader", py_getheader, METH_VARARGS, "BeckyAPI GetHeader"},
    {"GetSpecifiedHeader", py_getspecifiedheader, METH_VARARGS, "BeckyAPI GetSpecifiedHeader"},
    {"SetSpecifiedHeader", py_setspecifiedheader, METH_VARARGS, "BeckyAPI SetSpecifiedHeader"},
    {"GetText", py_gettext, METH_VARARGS, "BeckyAPI GetText"},
    {"SetText", py_settext, METH_VARARGS, "BeckyAPI SetText"},
    {"ComposeMail", py_composemail, METH_VARARGS, "BeckyAPI ComposeMail"},
    {"CompGetCharSet", py_compgetcharset, METH_VARARGS, "BeckyAPI CompGetCharSet"},
    {"CompGetSource", py_compgetsource, METH_VARARGS, "BeckyAPI CompGetSource"},
    {"CompSetSource", py_compsetsource, METH_VARARGS, "BeckyAPI CompSetSource"},
    {"CompGetHeader", py_compgetheader, METH_VARARGS, "BeckyAPI CompGetHeader"},
    {"CompGetSpecifiedHeader", py_compgetspecifiedheader, METH_VARARGS, "BeckyAPI CompGetSpecifiedHeader"},
    {"CompSetSpecifiedHeader", py_compsetspecifiedheader, METH_VARARGS, "BeckyAPI CompSetSpecifiedHeader"},
    {"CompGetText", py_compgettext, METH_VARARGS, "BeckyAPI CompGetText"},
    {"CompSetText", py_compsettext, METH_VARARGS, "BeckyAPI CompSetText"},
    {"CompAttachFile", py_compattachfile, METH_VARARGS, "BeckyAPI CompAttachFile"},
    {"ISO_2022_JP", py_iso2022jp, METH_VARARGS, "BeckyAPI ISO_2022_JP"},
    {"ISO_2022_KR", py_iso2022kr, METH_VARARGS, "BeckyAPI ISO_2022_KR"},
    {"HZ_GB2312", py_hzgb2312, METH_VARARGS, "BeckyAPI HZ_GB2312"},
    {"ISO_8859_2", py_iso88592, METH_VARARGS, "BeckyAPI ISO_8859_2"},
    {"EUC_JP", py_eucjp, METH_VARARGS, "BeckyAPI EUC_JP"},
    {"UTF_7", py_utf7, METH_VARARGS, "BeckyAPI UTF_7"},
    {"UTF_8", py_utf8, METH_VARARGS, "BeckyAPI UTF_8"},
    {"B64Convert", py_b64convert, METH_VARARGS, "BeckyAPI B64Convert"},
    {"QPConvert", py_qpconvert, METH_VARARGS, "BeckyAPI QPConvert"},
    {"MIMEHeader", py_mimeheader, METH_VARARGS, "BeckyAPI MIMEHeader"},
    {"SerializeRcpts", py_serializercpts, METH_VARARGS, "BeckyAPI SerializeRcpts"},
    {"GetUILanguage", py_getuilanguage, METH_VARARGS, "BeckyAPI GetUILanguage"},
    {"GetDpi", py_getdpi, METH_VARARGS, "BeckyAPI GetDpi"},
    {"GetFolderList", py_getfolderlist, METH_VARARGS, "BeckyAPI GetFolderListW"},
    {"GetSelectedText", py_getselectedtext, METH_VARARGS, "BeckyAPI GetSelectedTextW"},
    {"GetMailList", py_getmaillist, METH_VARARGS, "BeckyAPI GetMailListW"},
    {"SelectText", py_selecttext, METH_VARARGS, "BeckyAPI SelectTextW"},
    {"GetSelectedMails", py_getselectedmails, METH_VARARGS, "BeckyAPI GetSelectedMails"},
    {"GetColorLabel", py_getcolorlabel, METH_VARARGS, "BeckyAPI GetColorLabel"},
    {"SetColorLabel", py_setcolorlabel, METH_VARARGS, "BeckyAPI SetColorLabel"},
    {"SetFlag", py_setflag, METH_VARARGS, "BeckyAPI SetFlag"},
    {"CompGetSelectedText", py_compgetselectedtext, METH_VARARGS, "BeckyAPI CompGetSelectedTextW"},
    {"CompReplaceSelection", py_compreplaceselection, METH_VARARGS, "BeckyAPI CompReplaceSelectionW"},
    {"RegisterCommand", py_registercommand, METH_VARARGS, "BeckyAPI RegisterCommand"},
    {"RegisterUICallback", py_registeruicallback, METH_VARARGS, "BeckyAPI RegisterUICallback"},
    {"startup", py_getstartup, METH_NOARGS, "beckpy Get startup list"},
    {"reloadstartup", py_reloadstartup, METH_VARARGS, "beckpy Reload startup"},
    {"callback", py_getcallback, METH_NOARGS, "beckpy Get callback list"},
    {"uicallback", py_getuicallback, METH_NOARGS, "beckpy Get uicallback list"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef beckyapi_module = {
    PyModuleDef_HEAD_INIT,
    "bka",       // Python側でのモジュール名
    NULL,
    -1,
    BeckyAPIMethods
};

PyMODINIT_FUNC PyInit_BeckyAPI(void) {
    PyObject* m = PyModule_Create(&beckyapi_module);
    if (m) {
        if (PyModule_AddStringConstant(m, "PLUGIN_VERSION", BECKPY_VERSION) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_MAIN", BKC_MENU_MAIN) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_LISTVIEW", BKC_MENU_LISTVIEW) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_TREEVIEW", BKC_MENU_TREEVIEW) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_MSGVIEW", BKC_MENU_MSGVIEW) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_MSGEDIT", BKC_MENU_MSGEDIT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_TASKTRAY", BKC_MENU_TASKTRAY) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_COMPOSE", BKC_MENU_COMPOSE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_COMPEDIT", BKC_MENU_COMPEDIT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_MENU_COMPREF", BKC_MENU_COMPREF) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_ADDRESSBOOKICON", BKC_BITMAP_ADDRESSBOOKICON) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_ADDRESSPERSON", BKC_BITMAP_ADDRESSPERSON) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_ANIMATION", BKC_BITMAP_ANIMATION) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_FOLDERCOLOR", BKC_BITMAP_FOLDERCOLOR) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_FOLDERICON", BKC_BITMAP_FOLDERICON) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_LISTICON", BKC_BITMAP_LISTICON) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_PRIORITYSTAMP", BKC_BITMAP_PRIORITYSTAMP) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_RULETREEICON", BKC_BITMAP_RULETREEICON) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_TEMPLATEFOLDER", BKC_BITMAP_TEMPLATEFOLDER) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_WHATSNEWLIST", BKC_BITMAP_WHATSNEWLIST) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_LISTICON2", BKC_BITMAP_LISTICON2) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_BITMAP_AGENTS", BKC_BITMAP_AGENTS) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_ADDRESSBOOK", BKC_ICON_ADDRESSBOOK) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_ANIMATION1_SMALL", BKC_ICON_ANIMATION1_SMALL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_ANIMATION2_SMALL", BKC_ICON_ANIMATION2_SMALL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_COMPOSEFRAME", BKC_ICON_COMPOSEFRAME) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_MAINFRAME", BKC_ICON_MAINFRAME) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_NEWARRIVAL1_SMALL", BKC_ICON_NEWARRIVAL1_SMALL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ICON_NEWARRIVAL2_SMALL", BKC_ICON_NEWARRIVAL2_SMALL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_TOOLBAR_ADDRESSBOOK", BKC_TOOLBAR_ADDRESSBOOK) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_TOOLBAR_COMPOSEFRAME", BKC_TOOLBAR_COMPOSEFRAME) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_TOOLBAR_HTMLEDITOR", BKC_TOOLBAR_HTMLEDITOR) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_TOOLBAR_MAINFRAME", BKC_TOOLBAR_MAINFRAME) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ONSEND_ERROR", BKC_ONSEND_ERROR) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_ONSEND_PROCESSED", BKC_ONSEND_PROCESSED) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FILTER_DEFAULT", BKC_FILTER_DEFAULT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FILTER_PASS", BKC_FILTER_PASS) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FILTER_DONE", BKC_FILTER_DONE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FILTER_NEXT", BKC_FILTER_NEXT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_NOTHING", ACTION_NOTHING) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_MOVEFOLDER", ACTION_MOVEFOLDER) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_COLORLABEL", ACTION_COLORLABEL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_SETFLAG", ACTION_SETFLAG) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_SOUND", ACTION_SOUND) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_RUNEXE", ACTION_RUNEXE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_REPLY", ACTION_REPLY) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_FORWARD", ACTION_FORWARD) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_LEAVESERVER", ACTION_LEAVESERVER) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "ACTION_ADDHEADER", ACTION_ADDHEADER) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_READ", MESSAGE_READ) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_FORWARDED", MESSAGE_FORWARDED) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_REPLIED", MESSAGE_REPLIED) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_ATTACHMENT", MESSAGE_ATTACHMENT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_PARTIAL", MESSAGE_PARTIAL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_REDIRECT", MESSAGE_REDIRECT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MESSAGE_FLAGGED", 0x00001000) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_COMPOSE1", COMPOSE_MODE_COMPOSE1) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_COMPOSE2", COMPOSE_MODE_COMPOSE2) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_COMPOSE3", COMPOSE_MODE_COMPOSE3) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_TEMPLATE", COMPOSE_MODE_TEMPLATE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_REPLY1", COMPOSE_MODE_REPLY1) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_REPLY2", COMPOSE_MODE_REPLY2) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_REPLY3", COMPOSE_MODE_REPLY3) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_FORWARD1", COMPOSE_MODE_FORWARD1) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_FORWARD2", COMPOSE_MODE_FORWARD2) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "COMPOSE_MODE_FORWARD3", COMPOSE_MODE_FORWARD3) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKMENU_CMDUI_DISABLED", BKMENU_CMDUI_DISABLED) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKMENU_CMDUI_CHECKED", BKMENU_CMDUI_CHECKED) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FOLDER_CONTENTS", 0) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FOLDER_CREATED", 1) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FOLDER_RENAMED", 2) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "BKC_FOLDER_DELETED", 3) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_OK", MB_OK) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_OKCANCEL", MB_OKCANCEL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ABORTRETRYIGNORE", MB_ABORTRETRYIGNORE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_YESNOCANCEL", MB_YESNOCANCEL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_YESNO", MB_YESNO) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_RETRYCANCEL", MB_RETRYCANCEL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_CANCELTRYCONTINUE", MB_CANCELTRYCONTINUE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONHAND", MB_ICONHAND) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONERROR", MB_ICONERROR) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONSTOP", MB_ICONSTOP) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONQUESTION", MB_ICONQUESTION) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONEXCLAMATION", MB_ICONEXCLAMATION) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONWARNING", MB_ICONWARNING) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONASTERISK", MB_ICONASTERISK) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_ICONINFORMATION", MB_ICONINFORMATION) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_DEFBUTTON1", MB_DEFBUTTON1) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_DEFBUTTON2", MB_DEFBUTTON2) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_DEFBUTTON3", MB_DEFBUTTON3) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_DEFBUTTON4", MB_DEFBUTTON4) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_APPLMODAL", MB_APPLMODAL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_SYSTEMMODAL", MB_SYSTEMMODAL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "MB_TASKMODAL", MB_TASKMODAL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDABORT", IDABORT) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDCANCEL", IDCANCEL) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDCONTINUE", IDCONTINUE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDIGNORE", IDIGNORE) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDNO", IDNO) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDOK", IDOK) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDRETRY", IDRETRY) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDTRYAGAIN", IDTRYAGAIN) < 0) {
            Py_DECREF(m); return NULL;
        }
        if (PyModule_AddIntConstant(m, "IDYES", IDYES) < 0) {
            Py_DECREF(m); return NULL;
        }
    }
    return m;
}

