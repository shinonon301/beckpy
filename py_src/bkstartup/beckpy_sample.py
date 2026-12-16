# Becky コードバックサンプルスクリプト
# bkstartupフォルダに置くこと
# すべてのコールバックを受信し、logに出力するだけ
#   2026/12 shinonon
# Tips:
#   エクスプローラで shell:sendto を開いて、右クリックからショートカットを作成し、
#     リンク先：powershell.exe -NoExit Get-Content -Wait -Tail 10 -Encoding UTF8 -Path
#     ショーカット名：tail
#   として、エクスプローラの PlugIns\beckpy\log\log_bkstartup.beckpy_sample.log
#   を、右クリック→送る→tailとすると、logファイルをリアルタイムに確認できます


import bka
import logger

log = logger.Logger()
log.info("Start")

def BKC_OnStart() -> None:
    # Becky!起動時に呼ばれる
    try:
        log.debug()
    except Exception as e:
        log.error(e)

def BKC_OnExit() -> None:
    # Becky!終了時に呼ばれる
    try:
        log.debug()
    except Exception as e:
        log.error(e)
    finally:
        log.close()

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
    except Exception as e:
        log.error(e)

def BKC_OnOpenFolder(folid: str) -> None:
    # フォルダーを開いたときに呼ばれる
    try:
        # folid...フォルダーID
        log.debug(folid)
    except Exception as e:
        log.error(e)

def BKC_OnOpenMail(mailid: str) -> None:
    # メールを開いたときに呼ばれる
    try:
        # mailid...メールID
        log.debug(mailid)
    except Exception as e:
        log.error(e)

def BKC_OnEveryMinute() -> None:
    # 一定時間ごと(1分)に呼ばれる
    try:
        log.debug()
    except Exception as e:
        log.error(e)

def BKC_OnOpenCompose(hwnd: int, nmode: int) -> None:
    # メール作成ウィンドウを開いたときに呼ばれる
    try:
        # hwnd...メール作成ウィンドウのHandle
        # nmode...メール作成ウィンドウを開いたモード
        #         bka.COMPOSE_MODE_COMPOSE1 ... 新規
        #         bka.COMPOSE_MODE_COMPOSE2 ... 返信アドレスから作成
        #         bka.COMPOSE_MODE_COMPOSE3 ... 選択したメールアドレスから
        #         bka.COMPOSE_MODE_TEMPLATE ... テンプレートから作成
        #         bka.COMPOSE_MODE_REPLY1 ... 返信
        #         bka.COMPOSE_MODE_REPLY2 ... 全員に返信
        #         bka.COMPOSE_MODE_REPLY3 ... 選択したアドレスに返信
        #         bka.COMPOSE_MODE_FORWARD1 ... 転送
        #         bka.COMPOSE_MODE_FORWARD2 ... リダイレクト
        #         bka.COMPOSE_MODE_FORWARD3 ... 元メールを添付して転送
        log.debug(hwnd, nmode)
    except Exception as e:
        log.error(e)

def BKC_OnOutgoing(hwnd: int, nmode: int) -> int:
    # メール作成ウィンドウを閉じるときに呼ばれる
    try:
        # hwnd...メール作成ウィンドウのHandle
        # nmode...どのように閉じられるか
        #         0 ... 送信箱
        #         1 ... 草稿
        #         2 ... リマインダー
        log.debug(hwnd, nmode)
    except Exception as e:
        log.error(e)
    # -1を返すと処理をキャンセルできる
    return 0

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
        log.debug(hwnd, hex(nkey), hex(nshift))
    except Exception as e:
        log.error(e)
    # 0以外を返すと押されたキーを処理したことになる
    return 0

def BKC_OnRetrieve(lpmessage: bytes, mailid: str) -> None:
    # メール受信時に呼ばれる
    try:
        # lpmessage...受信したメールソース
        # mailid...メールID
        log.debug(f"{lpmessage[:128]}... {mailid}")
    except Exception as e:
        log.error(e)

def BKC_OnSend(lpmessage: bytes) -> int:
    # メール送信時に呼ばれる
    try:
        # lpmessage...送信するメールソース
        log.debug(f"{lpmessage[:128]}...")
    except Exception as e:
        log.error(e)
    # bka.BKC_ONSEND_PROCESSED ... Becky!は送信せずにここでメール送信処理が正常に完了したものとして扱う
    # bka.BKC_ONSEND_ERROR ... Becky!はメール送信失敗として扱う
    # 0 ... Becky!に送信処理を任せる
    return 0

def BKC_OnFinishRetrieve(nnumber: int) -> None:
    # メールを受信したあとに呼ばれる
    try:
        # nnumber...受信メール数
        log.debug(nnumber)
    except Exception as e:
        log.error(e)

def BKC_OnDragDrop(lptgt: str, lpsrc: str, ncount: int, dropeffect: int) -> int:
    # メールをドラッグ＆ドロップしたときに呼ばれる
    try:
        # lptgt...ドロップ対象のフォルダID
        # lpsrc...ドラッグ元のフォルダID、またはメールID(複数の場合は\nで区切られる)
        # ncount...ドラッグ元の数
        # dropeffect...1=コピー、2=移動、4=リンク(Becky!ではフィルタリング設定で使っている)
        log.debug(lptgt, lpsrc, ncount, dropeffect)
    except Exception as e:
        log.error(e)
    # -1を返すとBecky!のドラッグ＆ドロップ処理をキャンセルできる
    return 0

def BKC_OnBeforeFilter2(lpmessage: byte, lpmailbox: str) -> tuple:
    # 受信メールフィルタリング時に呼ばれる
    try:
        # lpmessage...受信したメールソース
        # lpmailbox...受信したメールボックス
        log.debug(f"{lpmessage[:128]}... {lpmailbox}")
    except Exception as e:
        log.error(e)
    # (result:int, action:int, param:str) のtupleを返す
    # result...bka.BKC_FILTER_DEFAULT(0)=Becky!に任せる
    #          bka.BKC_FILTER_PASS=ルールを適用した後、そのルールが返すデフォルトのフィルタリングルールを適用
    #          bka.BKC_FILTER_DONE=ここで設定したルールだけを適用
    #          bka.BKC_FILTER_NEXT=別のルールを追加できるように、Becky!にこのコールバックを再度呼び出してもらうよう依頼
    # action...bka.ACTION_NOTHING=何もしない
    #          bka.ACTION_MOVEFOLDER=フォルダに移動
    #              param=フォルダID
    #                    XXXXXXXX.mb\FolderName\ ... 通常
    #                    \FolderName\ ... そのメールボックスの \FolderName\ に振り分け
    #          bka.ACTION_COLORLABEL=カラーラベル付加
    #              param=HEXカラーコード(BGR) e.g. 0088FF
    #          bka.ACTION_SETFLAG=フラグをセット
    #              param="F"...フラグセット、"R"...開封済み
    #          bka.ACTION_SOUND=サウンドを再生
    #              param=サウンドファイル名
    #          bka.ACTION_RUNEXE=EXEを実行
    #              param=実行コマンドライン。%1はメールソースファイル名に変換
    #          bka.ACTION_REPLY=自動返信
    #              param=返信テンプレート e.g. #Reply\MyReply
    #          bka.ACTION_FORWARD=自動転送
    #              param=転送テンプレート
    #                    e.g. #Forward\MyForward*mail@address
    #                         *mail@address (テンプレートなし)
    #          bka.ACTION_LEAVESERVER=サーバに残す/残さない
    #              param=1番目の数字...1=サーバから削除、0=サーバから削除しない
    #                    2番目の数字...1=メール破棄、0=通常
    #                    e.g. "0"=サーバから削除しない
    #                         "1 1"=KILLフィルタ
    #          bka.ACTION_ADDHEADER=独自ヘッダ付加
    #              param=付加するヘッダ文字列
    #                    e.g. "X-Plugindata1: test\r\nX-Plugindata2: test2"
    return (0, 0, "")

def BKC_OnFolderChanged(nEvent: int, folderid: str, oldid: str) -> None:
    # フォルダーの中身が変わったとき、フォルダーを作った・名前を変えた・
    # 移動した・削除したときに呼ばれます。
    # Becky! Ver.2.85.01 以降。それより前の版では呼ばれません。
    try:
        # nEvent:
        #     bka.BKC_FOLDER_CONTENTS:フォルダーの中身が変わった（メールの
        #                             追加・削除・移動、状態の変化など）。
        #                             何が変わったかは知らせません。
        #                             bka.GetMailList で調べてください。
        #     bka.BKC_FOLDER_CREATED: フォルダーを作った（コピーした）。
        #                             新しいフォルダーは仮の名前で作られ、
        #                             利用者が名前を入力すると
        #                             BKC_FOLDER_RENAMED が続きます。
        #     bka.BKC_FOLDER_RENAMED: フォルダーの名前を変えた、または移動
        #                             した（ごみ箱への移動を含む）。
        #     bka.BKC_FOLDER_DELETED: フォルダーを削除した。
        # lpFolderID: フォルダーの ID。BKC_FOLDER_DELETED のときは、削除する
        #             前の ID です。
        # lpOldID:    BKC_FOLDER_RENAMED のときは、前の ID。ほかのときは NULL。
        log.debug(nEvent, folderid, oldid)
    except Exception as e:
        log.error(e)

if "bkstartup." not in __name__:
    try:
        pass
    except Exception as e:
        log.error(e)
    finally:
        # ログ増殖防止
        log.close()
