////////////////////////////////////////////////////////////////////////////////////
// beckpy (Python Plugin for Becky! Internet Mail)
//
// Python API header
//
//   shinonon 2026/12

#ifndef _PYAPI_H
#define _PYAPI_H

#include "BeckyAPI.h"
extern CBeckyAPI bka; // You can have only one instance in a project.

extern HANDLE bkamutex;
#define BKAMUTEXMS 1000
#define BKAMUTEXNAME "Local\\beckpy_bkamutex"
#define BKAMUTEXERR PyErr_SetString(PyExc_TimeoutError, "beckpy: BeckyAPI Mutex lock conflict exception")
#define LENMAILID 512
#define LENCHARSET 256
#define LENHEADER 1024

extern void PyErr_MessageBox(void);
extern PyObject* py_messagebox(PyObject* self, PyObject* args);
extern PyObject* py_getversion(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_getdatafolder(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_command(PyObject* self, PyObject* args);
extern PyObject* py_getwindowhandles(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_gettempfolder(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_gettempfilename(PyObject* self, PyObject* args);
extern PyObject* py_setmessagetext(PyObject* self, PyObject* args);
extern PyObject* py_connect(PyObject* self, PyObject* args);
extern PyObject* py_getcurrentmailbox(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_setcurrentmailbox(PyObject* self, PyObject* args);
extern PyObject* py_getcurrentfolder(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_setcurrentfolder(PyObject* self, PyObject* args);
extern PyObject* py_getfolderdisplayname(PyObject* self, PyObject* args);
extern PyObject* py_getcurrentmail(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_setcurrentmail(PyObject* self, PyObject* args);
extern PyObject* py_getnextmail(PyObject* self, PyObject* args);
extern PyObject* py_setsel(PyObject* self, PyObject* args);
extern PyObject* py_appendmessage(PyObject* self, PyObject* args);
extern PyObject* py_nextunread(PyObject* self, PyObject* args);
extern PyObject* py_movemessages(PyObject* self, PyObject* args);
extern PyObject* py_moveselectedmessages(PyObject* self, PyObject* args);
extern PyObject* py_getstatus(PyObject* self, PyObject* args);
extern PyObject* py_setstatus(PyObject* self, PyObject* args);
extern PyObject* py_processmail(PyObject* self, PyObject* args);
extern PyObject* py_getcharset(PyObject* self, PyObject* args);
extern PyObject* py_getsource(PyObject* self, PyObject* args);
extern PyObject* py_setsource(PyObject* self, PyObject* args);
extern PyObject* py_getsize(PyObject* self, PyObject* args);
extern PyObject* py_getheader(PyObject* self, PyObject* args);
extern PyObject* py_getspecifiedheader(PyObject* self, PyObject* args);
extern PyObject* py_setspecifiedheader(PyObject* self, PyObject* args);
extern PyObject* py_gettext(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_settext(PyObject* self, PyObject* args);
extern PyObject* py_composemail(PyObject* self, PyObject* args);
extern PyObject* py_compgetcharset(PyObject* self, PyObject* args);
extern PyObject* py_compgetsource(PyObject* self, PyObject* args);
extern PyObject* py_compsetsource(PyObject* self, PyObject* args);
extern PyObject* py_compgetheader(PyObject* self, PyObject* args);
extern PyObject* py_compgetspecifiedheader(PyObject* self, PyObject* args);
extern PyObject* py_compsetspecifiedheader(PyObject* self, PyObject* args);
extern PyObject* py_compgettext(PyObject* self, PyObject* args);
extern PyObject* py_compsettext(PyObject* self, PyObject* args);
extern PyObject* py_compattachfile(PyObject* self, PyObject* args);
extern PyObject* py_iso2022jp(PyObject* self, PyObject* args);
extern PyObject* py_iso2022kr(PyObject* self, PyObject* args);
extern PyObject* py_hzgb2312(PyObject* self, PyObject* args);
extern PyObject* py_iso88592(PyObject* self, PyObject* args);
extern PyObject* py_eucjp(PyObject* self, PyObject* args);
extern PyObject* py_utf7(PyObject* self, PyObject* args);
extern PyObject* py_utf8(PyObject* self, PyObject* args);
extern PyObject* py_b64convert(PyObject* self, PyObject* args);
extern PyObject* py_qpconvert(PyObject* self, PyObject* args);
extern PyObject* py_mimeheader(PyObject* self, PyObject* args);
extern PyObject* py_serializercpts(PyObject* self, PyObject* args);
extern PyObject* py_getuilanguage(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_getdpi(PyObject* self, PyObject* args);
extern PyObject* py_getfolderlist(PyObject* self, PyObject* args);
extern PyObject* py_getselectedtext(PyObject* self, PyObject* args);
extern PyObject* py_getmaillist(PyObject* self, PyObject* args);
extern PyObject* py_selecttext(PyObject* self, PyObject* args);
extern PyObject* py_getselectedmails(PyObject* self, PyObject* Py_UNUSED(ignored));
extern PyObject* py_getcolorlabel(PyObject* self, PyObject* args);
extern PyObject* py_setcolorlabel(PyObject* self, PyObject* args);
extern PyObject* py_setflag(PyObject* self, PyObject* args);
extern PyObject* py_compgetselectedtext(PyObject* self, PyObject* args);
extern PyObject* py_compreplaceselection(PyObject* self, PyObject* args);
PyMODINIT_FUNC PyInit_BeckyAPI(void);

#ifndef Py_BEGIN_ALLOW_THREADS
#define Py_BEGIN_ALLOW_THREADS { \
        PyThreadState *_save = PyEval_SaveThread();
#endif
#ifndef Py_END_ALLOW_THREADS
#define Py_END_ALLOW_THREADS PyEval_RestoreThread(_save); \
        }
#endif

#endif  // _PYAPI_H
