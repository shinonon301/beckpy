# Becky!にメニューを追加するサンプルスクリプト
# ListViewの右クリックにメニューを追加します
#   2026/12 shinonon

import bka
import logger
import ctypes
import random

log = logger.Logger()
nid1 = 0
nid2 = 0

def cmdcallback(hwnd: int, lparam: int) -> None:
    log.debug(hwnd, lparam, lparam & 0xffff == nid1, lparam & 0xffff == nid2)
    if lparam & 0xffff == nid1:
        msg = f"beckpy テスト1 実行\n{bka.GetSpecifiedHeader('From')}"
        bka.MessageBox(0, msg, __name__, bka.MB_OK)
    elif lparam & 0xffff == nid2:
        msg = f"beckpy テスト2 実行\n{bka.GetSpecifiedHeader('Subject')}"
        bka.MessageBox(0, msg, __name__, bka.MB_OK)

def uicallback(hwnd: int, lparam: int) -> int:
    log.debug(hwnd, lparam, lparam & 0xffff == nid1, lparam & 0xffff == nid2)
    res = 0
    if random.randint(0, 1) == 1:
        res += bka.BKMENU_CMDUI_CHECKED
    #if random.randint(0, 1) == 1:
    #    res += bka.BKMENU_CMDUI_DISABLED
    return res

def BKC_OnStart() -> None:
    log.info("Start")

def BKC_OnExit() -> None:
    # Becky!終了時に呼ばれる
    try:
        log.close()
    except Exception as e:
        pass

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
        #log.debug(hwnd, hmenu, ntype)
        if ntype == bka.BKC_MENU_LISTVIEW:
            global nid1
            global nid2
            nid1 = bka.RegisterCommand("beckpylisttest1", ntype, cmdcallback)
            nid2 = bka.RegisterCommand("beckpylisttest2", ntype, cmdcallback)
            bka.RegisterUICallback(nid1, uicallback)
            bka.RegisterUICallback(nid2, uicallback)
            log.debug(nid1, nid2)
            user32 = ctypes.windll.user32
            user32.AppendMenuA(hmenu, 0, nid1, "beckpy テスト1".encode("sjis"))
            user32.AppendMenuA(hmenu, 0, nid2, "beckpy テスト2".encode("sjis"))
    except Exception as e:
        log.error(e)
