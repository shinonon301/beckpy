////////////////////////////////////////////////////////////////////////////////////
// beckpy (Python Plugin for Becky! Internet Mail)
//

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <mbstring.h>
#include <time.h>
#include <signal.h>
#define Py_LIMITED_API 0x030e0000
#include <Python.h>
#include "BeckyAPI.h"
#include "BkCommon.h"
#include "version.h"
#define PY_SSIZE_T_CLEAN

CBeckyAPI bka; // You can have only one instance in a project.

BOOL initialized = FALSE;
HINSTANCE g_hInstance = NULL;
HANDLE thCon = NULL;
DWORD thConId = 0;
int inited = 0;
PyThreadState* main_thread_state;
HWND hwndcon;
char szIni[_MAX_PATH+2]; // Ini file to save your plugin settings.
HANDLE bkamutex;
int nKeyConsole = 0, nKeyReload = 0;
int nShiftConsole = 0, nShiftReload = 0;
#define MAXMODULES 32
typedef struct {
	PyObject* module;
	PyObject* OnStart;
	PyObject* OnExit;
	PyObject* OnMenuInit;
	PyObject* OnOpenFolder;
	PyObject* OnOpenMail;
	PyObject* OnEveryMinute;
	PyObject* OnOpenCompose;
	PyObject* OnOutgoing;
	PyObject* OnKeyDispatch;
	PyObject* OnRetrieve;
	PyObject* OnSend;
	PyObject* OnFinishRetrieve;
	PyObject* OnPlugInSetup;
	PyObject* OnPlugInInfo;
	PyObject* OnDragDrop;
	PyObject* OnBeforeFilter2;
	PyObject* OnFolderChanged;
	char name[_MAX_PATH];
} startupmodule_t;
startupmodule_t StartupModule[MAXMODULES];
#define BKAMUTEXMS 1000
#define BKAMUTEXNAME "Local\\beckpy_bkamutex"
#define BKAMUTEXERR PyErr_SetString(PyExc_TimeoutError, "beckpy: BeckyAPI Mutex lock conflict exception")
#define LENMAILID 512
#define LENCHARSET 256
#define LENHEADER 1024
#ifndef Py_BEGIN_ALLOW_THREADS
#define Py_BEGIN_ALLOW_THREADS { \
		PyThreadState *_save = PyEval_SaveThread();
#endif
#ifndef Py_END_ALLOW_THREADS
#define Py_END_ALLOW_THREADS PyEval_RestoreThread(_save); \
		}
#endif

static void PyErr_MessageBox() {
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
				PyObject *bytesobj = PyUnicode_AsEncodedString(err_str, "cp932", "ignore");
				if (bytesobj) {
					char *sjis = NULL;
					Py_ssize_t size = 0;
					if (PyBytes_AsStringAndSize(bytesobj, &sjis, &size) >= 0) {
						MessageBox(0, sjis, "beckpy", MB_OK | MB_ICONEXCLAMATION);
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
		PyObject *sjismsg = PyUnicode_AsEncodedString(msg, "cp932", "ignore");
		PyObject *sjiscaption = PyUnicode_AsEncodedString(caption, "cp932", "ignore");
		LPCSTR lpText = PyBytes_AsString(sjismsg);
		LPCSTR lpCaption = PyBytes_AsString(sjiscaption);
		int result;
		Py_BEGIN_ALLOW_THREADS
		result = MessageBox(hwnd, lpText, lpCaption, cmd);
		Py_END_ALLOW_THREADS
		Py_DECREF(sjismsg);
		Py_DECREF(sjiscaption);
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
		const char* type;
		if (PyArg_ParseTuple(args, "s", &type)) {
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
		BOOL b;
		if (PyArg_ParseTuple(args, "b", &b)) {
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
		bool bBackScroll, bGoNext;
		if (PyArg_ParseTuple(args, "bb", &bBackScroll, &bGoNext)) {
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
		bool bcopy;
		if (PyArg_ParseTuple(args, "ssb", &folid, &mailids, &bcopy)) {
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
		bool bcopy;
		if (PyArg_ParseTuple(args, "sb", &folid, &bcopy)) {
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
		DWORD dwset, dwreset;
		if (PyArg_ParseTuple(args, "skk", &mailid, &dwset, &dwreset)) {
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
			bka.CompSetSource(hwnd, source);	// なぜか落ちる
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
		HWND hwnd;
		if (PyArg_ParseTuple(args, "i", &hwnd)) {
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
		const char* mailbox;
		if (PyArg_ParseTuple(args, "s", &mailbox)) {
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
		HWND hwnd;
		if (PyArg_ParseTuple(args, "i", &hwnd)) {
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
		DWORD flag;
		if (PyArg_ParseTuple(args, "si", &folid, &flag)) {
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
		int idx;
		int flag;
		if (PyArg_ParseTuple(args, "Oii", &py_text, &idx, &flag)) {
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
		COLORREF col;
		if (PyArg_ParseTuple(args, "si", &mailid, &col)) {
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
	{NULL, NULL, 0, NULL}
};

static struct PyModuleDef beckyapi_module = {
	PyModuleDef_HEAD_INIT,
	"bka",		 // Python側でのモジュール名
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

void clear_startupmodule(int i)
{
	if (i >= 0 && i < MAXMODULES) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnStart) {
				Py_DECREF(StartupModule[i].OnStart);
				StartupModule[i].OnStart = NULL;
			}
			if (StartupModule[i].OnExit) {
				Py_DECREF(StartupModule[i].OnExit);
				StartupModule[i].OnExit = NULL;
			}
			if (StartupModule[i].OnMenuInit) {
				Py_DECREF(StartupModule[i].OnMenuInit);
				StartupModule[i].OnMenuInit = NULL;
			}
			if (StartupModule[i].OnOpenFolder) {
				Py_DECREF(StartupModule[i].OnOpenFolder);
				StartupModule[i].OnOpenFolder = NULL;
			}
			if (StartupModule[i].OnOpenMail) {
				Py_DECREF(StartupModule[i].OnOpenMail);
				StartupModule[i].OnOpenMail = NULL;
			}
			if (StartupModule[i].OnEveryMinute) {
				Py_DECREF(StartupModule[i].OnEveryMinute);
				StartupModule[i].OnEveryMinute = NULL;
			}
			if (StartupModule[i].OnOpenCompose) {
				Py_DECREF(StartupModule[i].OnOpenCompose);
				StartupModule[i].OnOpenCompose = NULL;
			}
			if (StartupModule[i].OnOutgoing) {
				Py_DECREF(StartupModule[i].OnOutgoing);
				StartupModule[i].OnOutgoing = NULL;
			}
			if (StartupModule[i].OnKeyDispatch) {
				Py_DECREF(StartupModule[i].OnKeyDispatch);
				StartupModule[i].OnKeyDispatch = NULL;
			}
			if (StartupModule[i].OnRetrieve) {
				Py_DECREF(StartupModule[i].OnRetrieve);
				StartupModule[i].OnRetrieve = NULL;
			}
			if (StartupModule[i].OnSend) {
				Py_DECREF(StartupModule[i].OnSend);
				StartupModule[i].OnSend = NULL;
			}
			if (StartupModule[i].OnFinishRetrieve) {
				Py_DECREF(StartupModule[i].OnFinishRetrieve);
				StartupModule[i].OnFinishRetrieve = NULL;
			}
			if (StartupModule[i].OnPlugInSetup) {
				Py_DECREF(StartupModule[i].OnPlugInSetup);
				StartupModule[i].OnPlugInSetup = NULL;
			}
			if (StartupModule[i].OnPlugInInfo) {
				Py_DECREF(StartupModule[i].OnPlugInInfo);
				StartupModule[i].OnPlugInInfo = NULL;
			}
			if (StartupModule[i].OnDragDrop) {
				Py_DECREF(StartupModule[i].OnDragDrop);
				StartupModule[i].OnDragDrop = NULL;
			}
			if (StartupModule[i].OnBeforeFilter2) {
				Py_DECREF(StartupModule[i].OnBeforeFilter2);
				StartupModule[i].OnBeforeFilter2 = NULL;
			}
			if (StartupModule[i].OnFolderChanged) {
				Py_DECREF(StartupModule[i].OnFolderChanged);
				StartupModule[i].OnFolderChanged = NULL;
			}
			Py_DECREF(StartupModule[i].module);
			StartupModule[i].module = NULL;
			strcpy(StartupModule[i].name, "");
			PyGILState_Release(gstate);
		}
	}
}

int init_startupmodules(void)
{
	WIN32_FIND_DATAA findFileData;
	char path[_MAX_PATH];
	strncpy(path, bka.GetDataFolder(), sizeof(path) - 1);
	strncat(path, "PlugIns\\beckpy\\bkstartup\\*.py", sizeof(path) - strlen(path) - 1);
	HANDLE hFind = FindFirstFileA(path, &findFileData);
	if (hFind != INVALID_HANDLE_VALUE) {
		do {
			if (!(findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
				char name[_MAX_PATH], pyname[_MAX_PATH];
				strncpy(pyname, findFileData.cFileName, sizeof(pyname)-1);
				char *dot = strrchr(pyname, '.');
				if (dot) {
					int idx;
					*dot = '\0';
					strcpy(name, "bkstartup.");
					strncat(name, pyname, sizeof(name) - strlen(name) - 1);
					PyGILState_STATE gstate = PyGILState_Ensure();
					idx = -1;
					for (int i = 0; i < MAXMODULES; i++) {
						if (StartupModule[i].module) {
							if (strcmp(name, StartupModule[i].name) == 0) {
								idx = -1;
								break;
							}
						} else {
							if (idx < 0) {
								idx = i;
							}
						}
					}
					if (idx >= 0) {
						PyObject* pName = PyUnicode_FromString(name);
						StartupModule[idx].module = PyImport_Import(pName);
						if (StartupModule[idx].module == NULL) {
							PyErr_MessageBox();
							strcpy(StartupModule[idx].name, "");
						} else {
							strcpy(StartupModule[idx].name, name);
						}
						Py_DECREF(pName);
					}
					PyGILState_Release(gstate);
				}
			}
		} while (FindNextFileA(hFind, &findFileData) != 0);
		FindClose(hFind);
	}
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (!(StartupModule[i].OnStart = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnStart"))) PyErr_Clear();
			if (!(StartupModule[i].OnExit = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnExit"))) PyErr_Clear();
			if (!(StartupModule[i].OnMenuInit = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnMenuInit"))) PyErr_Clear();
			if (!(StartupModule[i].OnOpenFolder = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnOpenFolder"))) PyErr_Clear();
			if (!(StartupModule[i].OnOpenMail = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnOpenMail"))) PyErr_Clear();
			if (!(StartupModule[i].OnEveryMinute = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnEveryMinute"))) PyErr_Clear();
			if (!(StartupModule[i].OnOpenCompose = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnOpenCompose"))) PyErr_Clear();
			if (!(StartupModule[i].OnOutgoing = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnOutgoing"))) PyErr_Clear();
			if (!(StartupModule[i].OnKeyDispatch = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnKeyDispatch"))) PyErr_Clear();
			if (!(StartupModule[i].OnRetrieve = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnRetrieve"))) PyErr_Clear();
			if (!(StartupModule[i].OnSend = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnSend"))) PyErr_Clear();
			if (!(StartupModule[i].OnFinishRetrieve = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnFinishRetrieve"))) PyErr_Clear();
			if (!(StartupModule[i].OnDragDrop = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnDragDrop"))) PyErr_Clear();
			if (!(StartupModule[i].OnBeforeFilter2 = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnBeforeFilter2"))) PyErr_Clear();
			if (!(StartupModule[i].OnFolderChanged = PyObject_GetAttrString(StartupModule[i].module, "BKC_OnFolderChanged"))) PyErr_Clear();
			PyGILState_Release(gstate);
		}
	}
	return 0;
}

#ifdef __cplusplus
extern "C"{
#endif
int WINAPI BKC_OnStart();
#ifdef __cplusplus
}
#endif

void WINAPI ReloadModuleProc(HWND hWnd, LPARAM lParam)
{
	for (int i = 0; i < MAXMODULES; i++)
	{
		if (StartupModule[i].module) {
			char name[_MAX_PATH];
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnExit && PyCallable_Check(StartupModule[i].OnExit)) {
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnExit, NULL);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyObject *pReloadModule = PyImport_ReloadModule(StartupModule[i].module);
			strcpy(name, StartupModule[i].name);
			clear_startupmodule(i);
			if (pReloadModule == NULL) {
				PyErr_MessageBox();
			} else {
				StartupModule[i].module = pReloadModule;
				strcpy(StartupModule[i].name, name);
			}
			PyGILState_Release(gstate);
		}
	}
	init_startupmodules();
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
	PyObject* code = Py_CompileString(
		"import os, sys, re, bka\n"
		// Python32bit版のライブラリをimportできるようにpath追加
		"for path in sys.path:\n"
		"	 m = re.search(r\"(^.+Python\\d+\\-32)\", path)\n"
		"	 if m:\n"
		"		 sys.path.append(m.group(1))\n"
		"		 sys.path.append(m.group(1) + \"\\Lib\\site-packages\")\n"
		"		 break\n"
		// メールディレクトリ\PlugIns\beckpyもpathに追加
		"dir = os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy')\n"
		"sys.path.append(dir)\n"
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
BOOL APIENTRY DllMain(HANDLE hModule, DWORD	 ul_reason_for_call, LPVOID lpReserved)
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
				for(int i = 0; i < MAXMODULES; i++) {
					StartupModule[i].module = NULL;
					StartupModule[i].OnStart = NULL;
					StartupModule[i].OnExit = NULL;
					StartupModule[i].OnMenuInit = NULL;
					StartupModule[i].OnOpenFolder = NULL;
					StartupModule[i].OnOpenMail = NULL;
					StartupModule[i].OnEveryMinute = NULL;
					StartupModule[i].OnOpenCompose = NULL;
					StartupModule[i].OnOutgoing = NULL;
					StartupModule[i].OnKeyDispatch = NULL;
					StartupModule[i].OnRetrieve = NULL;
					StartupModule[i].OnSend = NULL;
					StartupModule[i].OnFinishRetrieve = NULL;
					StartupModule[i].OnPlugInSetup = NULL;
					StartupModule[i].OnPlugInInfo = NULL;
					StartupModule[i].OnDragDrop = NULL;
					StartupModule[i].OnBeforeFilter2 = NULL;
					StartupModule[i].OnFolderChanged = NULL;
					strcpy(StartupModule[i].name, "");
				}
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
		"	 con = code.InteractiveConsole()\n"
		"	 con.push(\"import os, bka, sys, runpy\")\n"
		"	 con.push(\"os.chdir(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy'))\")\n"
		"	 con.push(\"def runscript(scriptfile: str):\")\n"
		"	 con.push(\"    _ = runpy.run_path(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy', os.path.basename(scriptfile)), run_name=os.path.splitext(os.path.basename(scriptfile))[0])\")\n"
		"	 con.push(\"\")\n"
		"	 con.interact(banner='Becky! Internet Mail Version '+bka.GetVersion()+'\\nPython '+sys.version+'\\nWelcome to beckpy ver." BECKPY_VERSION " console. Type exit() or Ctrl-Z to close.')\n"
		"except SystemExit:\n"
		"	 pass\n"
		"finally:\n"
		"	 sys.stdin.close()\n"
		"	 sys.stdout.close()\n"
		"	 sys.stderr.close()\n"
		"	 sys.stdin, sys.stdout, sys.stderr = _orig_in, _orig_out, _orig_err\n",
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

/////////////////////////////////////////////////////////////////////////////////////////////
// Callbacks from Becky!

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
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnStart && PyCallable_Check(StartupModule[i].OnStart)) {
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnStart, NULL);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// Always return 0.
	return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when the main window is closing.
int WINAPI BKC_OnExit()
{
	for(int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnExit && PyCallable_Check(StartupModule[i].OnExit)) {
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnExit, NULL);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
		clear_startupmodule(i);
	}
	if (thCon) {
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
			UINT nID2 = bka.RegisterCommand("beckpyRestart", nType, ReloadModuleProc);
			if (!bka.GetUILanguage || tolower(bka.GetUILanguage()[0]) == 'j') {
				AppendMenu(hBeckpyMenu, MF_STRING, nID, "コンソールウィンドウを開く");
				AppendMenu(hBeckpyMenu, MF_STRING, nID2, "Startupスクリプトを再読み込み");
			} else {
				AppendMenu(hBeckpyMenu, MF_STRING, nID, "Open Python Console");
				AppendMenu(hBeckpyMenu, MF_STRING, nID2, "Reload Startup");
			}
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
			for (int i = 0; i < MAXMODULES; i++) {
				if (StartupModule[i].module) {
					PyGILState_STATE gstate = PyGILState_Ensure();
					if (StartupModule[i].OnMenuInit && PyCallable_Check(StartupModule[i].OnMenuInit)) {
						PyObject *pArgs = PyTuple_Pack(3,
							PyLong_FromUnsignedLong((unsigned long)hWnd),
							PyLong_FromUnsignedLong((unsigned long)hMenu),
							PyLong_FromLong(nType));
						PyObject *pValue = PyObject_CallObject(StartupModule[i].OnMenuInit, pArgs);
						Py_DECREF(pArgs);
						if(pValue) {
							Py_DECREF(pValue);
						} else {
							PyErr_Clear();
						}
					} else {
						PyErr_Clear();
					}
					PyGILState_Release(gstate);
				}
			}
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
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnOpenFolder && PyCallable_Check(StartupModule[i].OnOpenFolder)) {
				PyObject *pArgs = PyTuple_Pack(1, PyUnicode_Decode(lpFolderID ? lpFolderID : "", lpFolderID ? strlen(lpFolderID) : 0, "cp932", "ignore"));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnOpenFolder, pArgs);
				Py_DECREF(pArgs);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// Always return 0.
	return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when a mail is selected.
int WINAPI BKC_OnOpenMail(LPCTSTR lpMailID)
{
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnOpenMail && PyCallable_Check(StartupModule[i].OnOpenMail)) {
				PyObject *pArgs = PyTuple_Pack(1, PyUnicode_Decode(lpMailID ? lpMailID : "", lpMailID ? strlen(lpMailID) : 0, "cp932", "ignore"));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnOpenMail, pArgs);
				Py_DECREF(pArgs);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// Always return 0.
	return 0;
}

////////////////////////////////////////////////////////////////////////
// Called every minute.
int WINAPI BKC_OnEveryMinute()
{
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnEveryMinute && PyCallable_Check(StartupModule[i].OnEveryMinute)) {
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnEveryMinute, NULL);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// Always return 0.
	return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when a compose windows is opened.
int WINAPI BKC_OnOpenCompose(HWND hWnd, int nMode/* See COMPOSE_MODE_* in BeckyApi.h */)
{
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnOpenCompose && PyCallable_Check(StartupModule[i].OnOpenCompose)) {
				PyObject *pArgs = PyTuple_Pack(2,
					PyLong_FromUnsignedLong((unsigned long)hWnd),
					PyLong_FromLong(nMode));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnOpenCompose, pArgs);
				Py_DECREF(pArgs);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// Always return 0.
	return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when the composing message is saved.
int WINAPI BKC_OnOutgoing(HWND hWnd, int nMode/* 0:SaveToOutbox, 1:SaveToDraft, 2:SaveToReminder*/) 
{
	int res = 0;
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnOutgoing && PyCallable_Check(StartupModule[i].OnOutgoing)) {
				PyObject *pArgs = PyTuple_Pack(2,
					PyLong_FromUnsignedLong((unsigned long)hWnd),
					PyLong_FromLong(nMode));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnOutgoing, pArgs);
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
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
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
		ReloadModuleProc(0, 0);
		return 1;
	}
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnKeyDispatch && PyCallable_Check(StartupModule[i].OnKeyDispatch)) {
				PyObject *pArgs = PyTuple_Pack(3,
					PyLong_FromUnsignedLong((unsigned long)hWnd),
					PyLong_FromLong(nKey),
					PyLong_FromLong(nShift));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnKeyDispatch, pArgs);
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
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
		if (res) break;
	}
	return 0;
}

////////////////////////////////////////////////////////////////////////
// Called when a message is retrieved and saved to a folder
int WINAPI BKC_OnRetrieve(LPCTSTR lpMessage/* Message source*/, LPCTSTR lpMailID/* Mail ID*/)
{
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnRetrieve && PyCallable_Check(StartupModule[i].OnRetrieve)) {
				PyObject *pArgs = PyTuple_Pack(2,
					PyBytes_FromStringAndSize(lpMessage ? lpMessage : "", lpMessage ? strlen(lpMessage) : 0),
					PyUnicode_Decode(lpMailID ? lpMailID : "", lpMailID ? strlen(lpMailID) : 0, "cp932", "ignore"));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnRetrieve, pArgs);
				Py_DECREF(pArgs);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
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
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnSend && PyCallable_Check(StartupModule[i].OnSend)) {
				PyObject *pArgs = PyTuple_Pack(1,
					PyBytes_FromStringAndSize(lpMessage ? lpMessage : "", lpMessage ? strlen(lpMessage) : 0));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnSend, pArgs);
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
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
		if (res) break;
	}
	// Return 0 to proceed the sending operation.
	return res;
}

////////////////////////////////////////////////////////////////////////
// Called when all messages are retrieved
int WINAPI BKC_OnFinishRetrieve(int nNumber/* Number of messages*/)
{
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnFinishRetrieve && PyCallable_Check(StartupModule[i].OnFinishRetrieve)) {
				PyObject *pArgs = PyTuple_Pack(1,
					PyLong_FromLong(nNumber));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnFinishRetrieve, pArgs);
				Py_DECREF(pArgs);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// Always return 0.
	return 0;
}


////////////////////////////////////////////////////////////////////////
// Called when plug-in setup is needed.
int WINAPI BKC_OnPlugInSetup(HWND hWnd)
{
	// Return nonzero if you have processed.
	// return 1;
	MessageBox(0, "beckpy Ver." BECKPY_VERSION "\n"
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
	/*
	lpTgt:	A folder ID of the target folder.
			You can assume it is a root mailbox, if the string
			contains only one '\' character.
	lpSrc:	Either a folder ID or mail IDs. Multiple mail IDs are
			separated by '\n' (0x0a).
			You can assume it is a folder ID, if the string
			doesn't contain '?' character.
	nCount:	Number of items to be dropped.
			It can be more than one, if you drop mail items.
	dropEffect: Type of drag and drop operation
			1: Copy
			2: Move
			4: Link (Used for filtering setup in Becky!)
	*/
	int res = 0;
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnDragDrop && PyCallable_Check(StartupModule[i].OnDragDrop)) {
				PyObject *pArgs = PyTuple_Pack(4,
					PyUnicode_Decode(lpTgt ? lpTgt : "", lpTgt ? strlen(lpTgt) : 0, "cp932", "ignore"),
					PyUnicode_Decode(lpSrc ? lpSrc : "", lpSrc ? strlen(lpSrc) : 0, "cp932", "ignore"),
					PyLong_FromLong(nCount),
					PyLong_FromLong(dropEffect));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnDragDrop, pArgs);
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
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
		if(res) break;
	}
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
	/*
	lpMessage: A complete message source, which ends with
	"<CRLF>.<CRLF>".
	lpnAction:	[out] Returns the filtering action to be applied.
		#define ACTION_NOTHING		-1	// Do nothing
		#define ACTION_MOVEFOLDER	0	// Move to a folder
		#define ACTION_COLORLABEL	1	// Set the color label
		#define ACTION_SETFLAG		2	// Set the flag
		#define ACTION_SOUND		3	// Make a sound
		#define ACTION_RUNEXE		4	// Run executable file
		#define ACTION_REPLY		5	// Reply to the message
		#define ACTION_FORWARD		6	// Forward the message
		#define ACTION_LEAVESERVER	7	// Leave/delete on the server.
		#define ACTION_ADDHEADER	8	// Add "X-" header to the top of the message. (Plug-in only feature)
	lpMailBox: ID of the mailbox that is retrieving the message. (XXXXXXXX.mb\)
	lppParam:	[out] Returns the pointer to the filtering parameter string.
		ACTION_MOVEFOLDER:	Folder name.
							e.g. XXXXXXXX.mb\FolderName\
							or \FolderName\ (begin with '\') to use
							the mailbox the message belongs.
		ACTION_COLORLABEL:	Color code(BGR) in hexadecimal. e.g. 0088FF
		ACTION_SETFLAG:		"F" to set flag. "R" to set read.
		ACTION_SOUND:		Name of the sound file.
		ACTION_RUNEXE:		Command line to execute. %1 will be replaced with the path to the file that contains the entire message.
		ACTION_REPLY:		Path to the template file without extension.
								e.g. #Reply\MyReply
		ACTION_FORWARD:		Path to the template file without extension. + "*" + Address to forward.
								e.g. #Forward\MyForward*mail@address
									 *mail@address (no template)
		ACTION_LEAVESERVER:	The string consists of one or two decimals. The second decimal is optional.
							Two decimals must be separated with a space.
							First decimal	1: Delete the message from the server.
											0: Leave the message on the server.
							Second decimal	1: Do not store the message to the folder.
											0: Store the message to the folder. (default action)
							e.g. 0 (Leave the message on the server.)
								 1 1 (Delete the message on the server and do not save. (Means KILL))
		ACTION_ADDHEADER	"X-Header:data" that will be added at the top of the incoming message.
							You can specify multiple headers by separating CRLF, but each header must
							begin with "X-". e.g. "X-Plugindata1: test\r\nX-Plugindata2: test2";
	*/
	int res = BKC_FILTER_DEFAULT;
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnBeforeFilter2 && PyCallable_Check(StartupModule[i].OnBeforeFilter2)) {
				PyObject *pArgs = PyTuple_Pack(2,
					PyBytes_FromStringAndSize(lpMessage ? lpMessage : "", lpMessage ? strlen(lpMessage) : 0),
					PyUnicode_Decode(lpMailBox ? lpMailBox : "", lpMailBox ? strlen(lpMailBox) : 0, "cp932", "ignore"));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnBeforeFilter2, pArgs);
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
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
		if(res != BKC_FILTER_DEFAULT) break;
	}
	/* Return values
	BKC_FILTER_DEFAULT	Do nothing and apply default filtering rules.
	BKC_FILTER_PASS		Apply default filtering rules after applying the rule it returns.
	BKC_FILTER_DONE		Do not apply default rules.
	BKC_FILTER_NEXT		Request Becky! to call this callback again so that another rules can be added.
	*/
	return res;
}

int WINAPI BKC_OnFolderChanged(int nEvent, LPCSTR lpFolderID, LPCSTR lpOldID)
{
	/*
	nEvent:		何が変わったか（この名前は BeckyApi.h には定義されて
				いません。使うときは自分で定義してください）
		0 (BKC_FOLDER_CONTENTS):  フォルダーの中身が変わった（メールの
								  追加・削除・移動、状態の変化など）。
								  何が変わったかは知らせません。
								  BKA_GetMailListW で調べてください。
		1 (BKC_FOLDER_CREATED):	  フォルダーを作った（コピーした）。
								  新しいフォルダーは仮の名前で作られ、
								  利用者が名前を入力すると
								  BKC_FOLDER_RENAMED が続きます。
		2 (BKC_FOLDER_RENAMED):	  フォルダーの名前を変えた、または移動
								  した（ごみ箱への移動を含む）。
		3 (BKC_FOLDER_DELETED):	  フォルダーを削除した。
	lpFolderID: フォルダーの ID。BKC_FOLDER_DELETED のときは、削除する
				前の ID です。
	lpOldID:	BKC_FOLDER_RENAMED のときは、前の ID。ほかのときは NULL。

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
	for (int i = 0; i < MAXMODULES; i++) {
		if (StartupModule[i].module) {
			PyGILState_STATE gstate = PyGILState_Ensure();
			if (StartupModule[i].OnFolderChanged && PyCallable_Check(StartupModule[i].OnFolderChanged)) {
				PyObject *pArgs = PyTuple_Pack(3,
					PyLong_FromLong(nEvent),
					PyUnicode_Decode(lpFolderID ? lpFolderID : "", lpFolderID ? strlen(lpFolderID) : 0, "cp932", "ignore"),
					PyUnicode_Decode(lpOldID ? lpOldID : "", lpOldID ? strlen(lpOldID) : 0, "cp932", "ignore"));
				PyObject *pValue = PyObject_CallObject(StartupModule[i].OnFolderChanged, pArgs);
				Py_DECREF(pArgs);
				if(pValue) {
					Py_DECREF(pValue);
				} else {
					PyErr_Clear();
				}
			} else {
				PyErr_Clear();
			}
			PyGILState_Release(gstate);
		}
	}
	// 常に 0 を返してください。
	return 0;
}


#ifdef __cplusplus
}
#endif
