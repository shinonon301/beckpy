# beckpy GUI ウィンドウ
# Becky!のメインメニューか、またはKeyDispatchから実行できる
# このスクリプトをReloadするとメニューから実行できなくなります
# (BKC_OnMenuInit-bka.BKC_MENU_MAINはBecky!起動時にしか呼ばれないため)
#   2026/12 shinonon

import bka
import logger
import os
import datetime
import glob
import ctypes
import runpy
import configparser
import threading
import time
import tkinter as tk
from tkinter import ttk

log = logger.Logger()
beckpygui = None
startkey = 0x00
startshift = 0x00
cmdid = 0

# beckpy.iniファイル名を得る
def getinifile():
    return os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "beckpy.ini")

# GUI本体
class BeckpyGUI:
    # 初期化
    def __init__(self):
        log.debug()
        self.root = None
        self.uijp = (bka.GetUILanguage() == "ja")
        self.stop_event = threading.Event()
        # 言語リソース
        self.res = {
            "スクリプト": "script",
            "bkstartup": "bkstartup",
            "ログ": "log",
            "設定": "setting",
            "ファイル名": "File Name",
            "更新日付": "Date",
            "実行": "Run",
            "編集": "Edit",
            "Reload": "Reload",
            "全てReload": "All Reload",
            "認識中コールバック": "Detected Callback",
            "コールバック未認識": "No Detect Callback",
            "Tailを開く": "Open Tail",
            "フォルダを開く": "Open Log Folder",
            "コンソールウィンドウを開く": "Open Console",
            "コンソール種類": "Console Type",
            "Command": "Command",
            "IDLE": "IDLE",
            "※要再起動": "* restart required",
            "beckpy GUI設定を開く": "Open beckpy GUI",
            "設定更新": "Apply",
        }
    
    def __del__(self):
        pass
    
    # Windowが生きているかどうか
    def is_root_alive(self) -> bool:
        try:
            return bool(self.root.winfo_exists())
        except:
            return False
    
    # 言語リソース取得    
    def restext(self, jptext: str) -> str:
        if self.uijp:
            return jptext
        elif jptext in self.res:
            return self.res[jptext]
        else:
            return jptext

    # タブを作る
    def maketab(self, parent):
        self.notebook = ttk.Notebook(parent)
        self.notebook.pack(fill="both", expand=True, padx=8, pady=8)
        # タブ1
        self.tab1 = ttk.Frame(self.notebook)
        self.notebook.add(self.tab1, text=f" {self.restext('スクリプト')} ")
        # タブ2
        self.tab2 = ttk.Frame(self.notebook)
        self.notebook.add(self.tab2, text=f" {self.restext('bkstartup')} ")
        # タブ3
        self.tab3 = ttk.Frame(self.notebook)
        self.notebook.add(self.tab3, text=f" {self.restext('ログ')} ")
        # タブ4
        self.tab4 = ttk.Frame(self.notebook)
        self.notebook.add(self.tab4, text=f" {self.restext('設定')} ")
        # タブ切り替え時のイベント
        def on_tab_changed(event):
            current_tab_index = event.widget.index("current")
            log.debug(current_tab_index)
            if current_tab_index == 0:
                self.update_scriptlist(self.tree_script)
            elif current_tab_index == 1:
                self.update_startuplist(self.tree_startup)
            elif current_tab_index == 2:
                self.update_loglist(self.tree_log)
            elif current_tab_index == 3:
                self.update_setting()
        self.notebook.bind("<<NotebookTabChanged>>", on_tab_changed)
    
    # スクリプトタブを作る
    def makescripttab(self, parent):
        columns = ("name", "date")
        frame_tvtb = ttk.Frame(parent)
        frame_tb = ttk.Frame(parent, height=200)
        frame_tb.pack(side="bottom")
        frame_btn = ttk.Frame(frame_tvtb, width=100)
        frame_tv = ttk.Frame(frame_tvtb)
        frame_tv.pack(side="left", fill="both", expand=True)
        frame_btn.pack(side="right")
        frame_tvtb.pack(side="top", fill="both", expand=True)
        self.tree_script = ttk.Treeview(frame_tv, columns=columns, show="headings", selectmode="browse")
        self.tree_script.heading("name", text=self.restext('ファイル名'))
        self.tree_script.heading("date", text=self.restext('更新日付'))
        self.tree_script.column("name", width=300, anchor="w")
        self.tree_script.column("date", width=200, anchor="w")
        self.update_scriptlist(self.tree_script)
        scrollbar = ttk.Scrollbar(frame_tv, orient="vertical", command=self.tree_script.yview)
        self.tree_script.configure(yscrollcommand=scrollbar.set)
        self.tree_script.pack(side="left", fill="both", expand=True)
        scrollbar.pack(side="right", fill="y")
        self.textbox_script = tk.Text(frame_tb, height=5)
        self.textbox_script.pack()
        btn_run = tk.Button(frame_btn, text=self.restext('実行'), command=self.on_click_run, padx=16, pady=4)
        btn_run.pack(side="top", padx=10, pady=10)
        btn_edit = tk.Button(frame_btn, text=self.restext('編集'), command=self.on_click_edit, padx=16, pady=4)
        btn_edit.pack(side="top", padx=10, pady=10)
        self.tree_script.bind("<<TreeviewSelect>>", self.on_tree_script_select)
    
    # スクリプトタブの選択ファイル名を得る
    def gettreefilename(self):
        if len(self.tree_script.selection()) == 0:
            return ""
        fn = os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", self.tree_script.item(self.tree_script.selection()[0], "values")[0])
        if os.path.isfile(fn):
            return fn
        else:
            return ""
    
    # スクリプトタブのファイル名リスト更新
    def update_scriptlist(self, tv):
        tv.delete(*tv.get_children())
        fns = glob.glob(os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "*.py"))
        fns.sort()
        for filename in fns:
            tv.insert("", "end",
                values=(
                    os.path.basename(filename),
                    str(datetime.datetime.fromtimestamp(int(os.stat(filename).st_mtime))))
                )
    
    # スクリプトタブのファイル名リスト選択イベント
    def on_tree_script_select(self, _event):
        self.textbox_script.delete("1.0", tk.END)
        fn = self.gettreefilename()
        log.debug(fn)
        if os.path.isfile(fn):
            with open(fn, "r", encoding="utf-8-sig") as f:
                for l in f.readlines():
                    if l[0] == "#":
                        self.textbox_script.insert(tk.END, l[1:].strip() + "\n")
                    else:
                        break
    
    # スクリプトタブの実行ボタン押下
    def on_click_run(self):
        fn = self.gettreefilename()
        log.debug(fn)
        if os.path.isfile(fn):
            _ = runpy.run_path(fn, run_name="__console__")
    
    # スクリプトタブの編集ボタン押下
    def on_click_edit(self):
        fn = self.gettreefilename()
        log.debug(fn)
        if os.path.isfile(fn):
            ctypes.windll.shell32.ShellExecuteW(None, "open", "pythonw.exe",
                "-m idlelib -e \"{}\"".format(fn), None, 1)
    
    # bkstartupタブを作る
    def makestartuptab(self, parent):
        columns = ("name", "date")
        frame_tvtb = ttk.Frame(parent)
        frame_btn = ttk.Frame(parent, width=100)
        frame_tv = ttk.Frame(frame_tvtb)
        frame_tv.pack(side="left", fill="both", expand=True)
        frame_tb = ttk.Frame(parent, height=200)
        frame_tb.pack(side="bottom")
        frame_btn.pack(side="right")
        frame_tvtb.pack(side="top", fill="both", expand=True)
        self.tree_startup = ttk.Treeview(frame_tv, columns=columns, show="headings", selectmode="browse")
        self.tree_startup.heading("name", text=self.restext('ファイル名'))
        self.tree_startup.heading("date", text=self.restext('更新日付'))
        self.tree_startup.column("name", width=300, anchor="w")
        self.tree_startup.column("date", width=200, anchor="w")
        self.update_startuplist(self.tree_startup)
        scrollbars = ttk.Scrollbar(frame_tv, orient="vertical", command=self.tree_startup.yview)
        self.tree_startup.configure(yscrollcommand=scrollbars.set)
        self.tree_startup.pack(side="left", fill="both", expand=True)
        scrollbars.pack(side="right", fill="y")
        self.textbox_startup = tk.Text(frame_tb, height=5, wrap="char")
        self.textbox_startup.pack(side="top")
        self.textbox_callback = tk.Text(frame_tb, height=3, wrap="char")
        self.textbox_callback.pack(side="bottom")
        btn_reload = tk.Button(frame_btn, text=self.restext('Reload'), command=self.on_click_reload, padx=16, pady=4)
        btn_reload.pack(side="top", padx=10, pady=10)
        btn_edit = tk.Button(frame_btn, text=self.restext('編集'), command=self.on_click_editstartup, padx=16, pady=4)
        btn_edit.pack(side="top", padx=10, pady=10)
        btn_allreload = tk.Button(frame_btn, text=self.restext('全てReload'), command=self.on_click_allreload, padx=16, pady=4)
        btn_allreload.pack(side="top", padx=10, pady=10)
        self.tree_startup.bind("<<TreeviewSelect>>", self.on_tree_startup_select)
    
    # bkstartupタブのReloadボタン押下
    def on_click_reload(self):
        mn = f"bkstartup.{os.path.splitext(os.path.basename(self.gettreestartupfilename()))[0]}"
        log.debug(mn)
        bka.reloadstartup(mn)
    
    # bkstartupタブの編集ボタン押下
    def on_click_editstartup(self):
        fn = self.gettreestartupfilename()
        log.debug(fn)
        ctypes.windll.shell32.ShellExecuteW(None, "open", "pythonw.exe",
            "-m idlelib -e \"{}\"".format(fn), None, 1)
    
    # bkstartupタブの全てReloadボタン押下
    def on_click_allreload(self):
        log.debug()
        bka.reloadstartup("")
    
    # bkstartupタブの選択ファイル名を得る
    def gettreestartupfilename(self):
        if len(self.tree_startup.selection()) == 0:
            return ""
        return os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "bkstartup",
            self.tree_startup.item(self.tree_startup.selection()[0], "values")[0])
    
    # bkstartupタブのファイル名リスト更新
    def update_startuplist(self, tv):
        tv.delete(*tv.get_children())
        fns = glob.glob(os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "bkstartup", "*.py"))
        fns.sort()
        for filename in fns:
            tv.insert("", "end",
                values=(
                    os.path.basename(filename),
                    str(datetime.datetime.fromtimestamp(int(os.stat(filename).st_mtime))))
                )
    
    # bkstartupタブのファイル名リスト選択イベント
    def on_tree_startup_select(self, _event):
        self.textbox_startup.delete("1.0", tk.END)
        fn = self.gettreestartupfilename()
        log.debug(fn)
        with open(fn, "r", encoding="utf-8-sig") as f:
            for l in f.readlines():
                if l[0] == "#":
                    self.textbox_startup.insert(tk.END, l[1:].strip() + "\n")
                else:
                    break
        self.textbox_callback.delete("1.0", tk.END)
        mn = f"bkstartup.{os.path.splitext(os.path.basename(fn))[0]}"
        if mn in bka.startup().keys():
            self.textbox_callback.insert(tk.END, f"{self.restext('認識中コールバック')}:" + ",".join(bka.startup()[mn]))
        else:
            self.textbox_callback.insert(tk.END, f"{self.restext('コールバック未認識')} {mn}")
    
    # ログタブを作る
    def makelogtab(self, parent):
        columns = ("name" )
        frame_btn = ttk.Frame(parent, width=100)
        frame_tv = ttk.Frame(parent)
        frame_tv.pack(side="left", fill="both", expand=True)
        frame_btn.pack(side="right")
        self.tree_log = ttk.Treeview(frame_tv, columns=columns, show="headings", selectmode="browse")
        self.tree_log.heading("name", text=self.restext('ファイル名'))
        self.tree_log.column("name", anchor="w")
        self.update_loglist(self.tree_log)
        scrollbar = ttk.Scrollbar(frame_tv, orient="vertical", command=self.tree_log.yview)
        self.tree_log.configure(yscrollcommand=scrollbar.set)
        self.tree_log.pack(side="left", fill="both", expand=True)
        scrollbar.pack(side="right", fill="y")
        btn_reload = tk.Button(frame_btn, text=self.restext('Tailを開く'), command=self.on_click_tail, padx=16, pady=4)
        btn_reload.pack(side="top", padx=10, pady=10)
        btn_openfol = tk.Button(frame_btn, text=self.restext('フォルダを開く'), command=self.on_click_openfol, padx=16, pady=4)
        btn_openfol.pack(side="top", padx=10, pady=10)
        self.tree_log.bind("<<TreeviewSelect>>", self.on_tree_log_select)
    
    # ログタブのTailを開くボタン押下
    def on_click_tail(self):
        fn = self.gettreelogfilename()
        log.debug(fn)
        if os.path.isfile(fn):
            ctypes.windll.shell32.ShellExecuteW(None, "open", "powershell.exe",
                "-NoExit get-content -Wait -Tail 10 -Encoding UTF8 -Path \"{}\"".format(fn), None, 1)
    
    # ログタブのフォルダを開くボタン押下
    def on_click_openfol(self):
        log.debug()
        ctypes.windll.shell32.ShellExecuteW(None, "open", "explorer.exe",
            "\"{}\"".format(os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "log")), None, 1)
    
    # ログタブの選択ファイル名を得る
    def gettreelogfilename(self):
        if len(self.tree_log.selection()) == 0:
            return ""
        fn = os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "log",
            self.tree_log.item(self.tree_log.selection()[0], "values")[0])
        log.debug(fn)
        if os.path.isfile(fn):
            return fn
        else:
            return ""
    
    # ログタブのファイル名リスト更新
    def update_loglist(self, tv):
        tv.delete(*tv.get_children())
        fns = glob.glob(os.path.join(bka.GetDataFolder(), "PlugIns", "beckpy", "log", "*.log*"))
        fns.sort(key=lambda x: -os.stat(x).st_mtime)
        for filename in fns:
            tv.insert("", "end",
                values=os.path.basename(filename))
    
    # ログタブのファイル名選択イベント
    def on_tree_log_select(self, _event):
        self.textbox_startup.delete("1.0", tk.END)
        fn = self.gettreelogfilename()
        # 何もしない
        log.debug(fn)
    
    # 設定タブを作る
    def makesettingtab(self, parent):
        frame_setting1 = ttk.Frame(parent)
        label11 = tk.Label(frame_setting1, text=f"{self.restext('コンソールウィンドウを開く')}  Key:")
        label11.pack(side="left")
        self.entry11 = ttk.Entry(frame_setting1, width=4)
        self.entry11.pack(side="left")
        label12 = tk.Label(frame_setting1, text="Shift:")
        label12.pack(side="left")
        self.entry12 = ttk.Entry(frame_setting1, width=4)
        self.entry12.pack(side="left")
        label13 = tk.Label(frame_setting1, text=self.restext('※要再起動'))
        label13.pack(side="right")
        frame_setting1.pack(side="top", pady=4)
        frame_setting2 = ttk.Frame(parent)
        label21 = tk.Label(frame_setting2, text=f"{self.restext('beckpy GUI設定を開く')}  Key:")
        label21.pack(side="left")
        self.entry21 = ttk.Entry(frame_setting2, width=4)
        self.entry21.pack(side="left")
        label22 = tk.Label(frame_setting2, text="Shift:")
        label22.pack(side="left")
        self.entry22 = ttk.Entry(frame_setting2, width=4)
        self.entry22.pack(side="left")
        frame_setting2.pack(side="top", pady=4)
        label3 = tk.Label(parent, text="* Key: VF_KEY, Shift: 0x20(+Ctrl), 0x40(+Shift), 0x60(+Ctrl+Shift), 0xfe(+Alt)")
        label3.pack(side="top", pady=4)
        frame_setting3 = ttk.Frame(parent)
        label31 = tk.Label(frame_setting3, text=f"{self.restext('コンソール種類')} ")
        label31.pack(side="left", padx=10)
        self.consel = tk.IntVar(value=0)
        radio31 = ttk.Radiobutton(frame_setting3, text=f"{self.restext('Command')}", variable=self.consel, value=0)
        radio31.pack(side="left")
        radio32 = ttk.Radiobutton(frame_setting3, text=f"{self.restext('IDLE')}", variable=self.consel, value=1)
        radio32.pack(side="left")
        frame_setting3.pack(side="top", pady=4)
        self.consel.set(0)
        frame_btn = ttk.Frame(parent)
        btn_reload = tk.Button(frame_btn, text=self.restext('設定更新'), command=self.apply_setting, padx=16, pady=4)
        btn_reload.pack(side="top")
        frame_btn.pack(side="bottom", pady=10)
    
    # 設定タブの中身更新
    def update_setting(self):
        inifn = getinifile()
        if os.path.isfile(inifn) != "":
            config = configparser.ConfigParser()
            config.read(inifn, encoding="utf-8-sig")
            try:
                ckey = config["beckpy"]["ConsoleKey"].split(",")
                if len(ckey) >= 2:
                    self.entry11.delete(0, tk.END)
                    key = int(ckey[0], 16)
                    if key > ord(" ") and key <= ord("z"):
                        self.entry11.insert(0, chr(key))
                    else:
                        self.entry11.insert(ckey[0])
                    self.entry12.delete(0, tk.END)
                    self.entry12.insert(0, ckey[1])
            except:
                self.entry11.delete(0, tk.END)
                self.entry12.delete(0, tk.END)
                pass
            try:
                rkey = config["beckpy"]["ReloadKey"].split(",")
                if len(rkey) >= 2:
                    self.entry21.delete(0, tk.END)
                    key = int(rkey[0], 16)
                    if key > ord(" ") and key <= ord("z"):
                        self.entry21.insert(0, chr(key))
                    else:
                        self.entry21.insert(rkey[0])
                    self.entry22.delete(0, tk.END)
                    self.entry22.insert(0, rkey[1])
            except:
                self.entry21.delete(0, tk.END)
                self.entry22.delete(0, tk.END)
                pass
            try:
                consel = config["beckpy"]["Console"]
                self.consel.set(int(consel))
            except:
                self.consel.set(0)
    
    # 設定タブの設定更新ボタン押下
    def apply_setting(self):
        def tohex(val):
            try:
                if len(str(val)) == 0:
                    return "0x00"
                if str(val)[0:2].lower() == "0x":
                    return val
                else:
                    return hex(ord(str(val)[0]))
            except:
                return "0x00"
        inifn = getinifile()
        log.debug(inifn)
        config = configparser.ConfigParser()
        config.read(inifn, encoding="utf-8-sig")
        config["beckpy"]["ConsoleKey"] = tohex(self.entry11.get())+","+tohex(self.entry12.get())
        config["beckpy"]["ReloadKey"] = tohex(self.entry21.get())+","+tohex(self.entry22.get())
        config["beckpy"]["Console"] = str(self.consel.get())
        log.debug(config["beckpy"])
        global startkey
        global startshift
        startkey = int(tohex(self.entry21.get()), 16)
        startshift = int(tohex(self.entry22.get()), 16)
        with open(inifn, "w", encoding="utf-8") as f:
            config.write(f)
    
    # GUIウィンドウ開始
    def start(self):
        log.debug()
        if self.is_root_alive():
            log.debug("Front")
            self.root.lift()
            self.root.focus_force()
        else:
            log.debug("New")
            self.root = tk.Tk()
            self.root.title("beckpy ver." + bka.PLUGIN_VERSION)
            self.root.geometry("640x480")
            self.maketab(self.root)
            self.makescripttab(self.tab1)
            self.makestartuptab(self.tab2)
            self.makelogtab(self.tab3)
            self.makesettingtab(self.tab4)
            self._check_stop()
            self.root.mainloop()
    
    # 非同期に閉じられるのを監視
    def _check_stop(self):
        if self.stop_event.is_set():
            self.root.quit()
            self.root.destroy()
        else:
            self.root.after(100, self._check_stop)
    
    # 非同期停止処理
    def asyncstop(self):
        self.stop_event.set()

def BKC_OnStart() -> None:
    # Becky!起動時に呼ばれる
    try:
        log.debug()
        global startkey
        global startshift
        inifn = getinifile()
        if os.path.isfile(inifn):
            config = configparser.ConfigParser()
            config.read(inifn, encoding="utf-8-sig")
            rkey = config["beckpy"]["ReloadKey"].split(",")
            if len(rkey) >= 2:
                startkey = int(rkey[0], 16)
                startshift = int(rkey[1], 16)
                log.debug(hex(startkey), hex(startshift))
        global beckpygui
        beckpygui = BeckpyGUI()
    except Exception as e:
        log.error(e)

def BKC_OnExit() -> None:
    # Becky!終了時に呼ばれる
    try:
        global beckpygui
        beckpygui.asyncstop()
        time.sleep(0.5)
        del beckpygui
    except:
        pass
    try:
        log.debug()
    except Exception as e:
        log.error(e)
    finally:
        log.close()

def cmdcallback(hwnd: int, lparam: int) -> None:
    log.debug(hwnd, lparam)
    global cmdid
    if cmdid > 0 and cmdid == lparam & 0xffff:
        global beckpygui
        beckpygui.start()

def BKC_OnMenuInit(hwnd: int, hmenu: int, ntype: int) -> None:
    # Becky!各ウィンドウのメニューが作成されるときに呼ばれる
    try:
        # hwnd...メニューが作成されるウィンドウのHandle
        # hmenu...メニューのHandle
        # nType...メニュータイプ
        #         bka.BKC_MENU_MAIN ... メインウィンドウ
        #         bka.BKC_MENU_LISTVIEW ... リストビュー
        #         bka.BKC_MENU_TREEVIEW ... ツリービュー
        #         bka.BKC_MENU_MSGVIEW ... メッセージビュー
        #         bka.BKC_MENU_MSGEDIT ... 編集時のメッセージビュー
        #         bka.BKC_MENU_TASKTRAY ... タスクトレイアイコン
        #         bka.BKC_MENU_COMPOSE ... メール作成ウィンドウ
        #         bka.BKC_MENU_COMPEDIT ... メール作成ウィンドウのエディター
        #         bka.BKC_MENU_COMPREF ... メール作成ウィンドウのリファレンスビュー
        log.debug(hwnd, hmenu, ntype)
        if ntype == bka.BKC_MENU_MAIN:
            # ここはBecky!起動時にしか通らない
            # ツール→beckpyメニューの下に、新たなメニューを追加
            user32 = ctypes.windll.user32
            submenu = user32.GetSubMenu(hmenu, 4)
            for i in range(user32.GetMenuItemCount(submenu)):
                len = user32.GetMenuStringW(submenu, i, None, 0, 0x00000400)
                text = ""
                if len > 0:
                    buf = ctypes.create_unicode_buffer(len + 1)
                    user32.GetMenuStringW(submenu, i, buf, len + 1, 0x00000400)
                    text = buf.value
                    if text == "beckpy":
                        submenu2 = user32.GetSubMenu(submenu, i)
                        global cmdid
                        cmdid = bka.RegisterCommand("beckpyGUI", ntype, cmdcallback)
                        if bka.GetUILanguage() == "ja":
                            user32.AppendMenuA(submenu2, 0, cmdid, "beckpy GUI設定".encode("sjis"))
                        else:
                            user32.AppendMenuA(submenu2, 0, cmdid, "beckpy GUI Settings".encode(""))
                        log.debug(cmdid)
    except Exception as e:
        log.error(e)

def BKC_OnKeyDispatch(hwnd: int, nkey: int, nshift: int) -> int:
    # キーが押下されたときに呼ばれる
    try:
        # hwnd...キーが押されたウィンドウのHandle
        # nkey...バーチャルキーコード
        # nshift...Shiftキー等の状態
        #          0x40 = Shift+
        #          0x20 = Ctrl+
        #          0x60 = Shift+Ctrl+
        #          0xfe = Alt+
        if hwnd == 0:
            global startkey
            global startshift
            if startkey != 0x00 and nkey == startkey and nshift == startshift:
                global beckpygui
                beckpygui.start()
                return 1
    except Exception as e:
        log.error(e)
    # 0以外を返すと押されたキーを処理したことになる
    return 0

if __name__ == "__console__":
    beckpygui = BeckpyGUI()
    beckpygui.start()

