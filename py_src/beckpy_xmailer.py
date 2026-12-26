# beckpyからWindows APIを操作するサンプルスクリプト
# X-MailerヘッダをBecky!ウィンドウタイトルに書く
#   2026/12 shinonon

import bka
import logger

if bka.GetVersion() >= "2.85.01":
    from Becky import Becky, MailStatus
    log = logger.Logger()
    log.info("Start")
    
    def xmailer(mail: Becky.Mail):
        try:
            import ctypes, re
            # メールヘッダをemail.message.EmailMessageで取り込む
            header = mail.header
            xmailer = "unknown"
            log.debug(header["X-Mailer"], header["User-Agent"], header["X-OriginatorOrg"])
            # ヘッダ情報を見てX-Mailerを判定
            if header["X-Mailer"]:
                xmailer = header["X-Mailer"]
            elif header["User-Agent"]:
                xmailer = header["User-Agent"]
            elif header["X-OriginatorOrg"]:
                xmailer = header["X-OriginatorOrg"]
            bk = Becky()
            # メインウィンドウのHWNDを得る
            wnd = bk.windowhandles[0]
            # WindowsAPI を使うために user32 を得る
            user32 = ctypes.windll.user32
            # WindowsAPI GetWindowTextLengthW を使ってBecky!メインウィンドウタイトルを得る
            len = user32.GetWindowTextLengthW(wnd)
            if len > 0:
                buf = ctypes.create_unicode_buffer(len+1)
                user32.GetWindowTextW(wnd, buf, len+1)
                # 既にX-Mailerが追加されていたら削除
                wtext = re.sub(r" 【.+】", "", buf.value)
                # X-Mailerを追記
                wtext += f" 【{xmailer}】"
                log.debug(wtext, buf.value)
                # WindowsAPI SetWindowTextLengthW を使ってBecky!メインウィンドウタイトルをセット
                user32.SetWindowTextW(wnd, wtext)
                # X-MailerがBecky!のものだったら、自分のより新しいかを確認
                m = re.search(r"Becky\! ver. ([\d\.]+)", xmailer)
                if m:
                    if m.group(1) > bk.becky_version:
                        # 新しかったらBecky!メインウィンドウのステータスバーに表示
                        txt = f"Becky!の新しいバージョンが出ているようです({m.group(1)})"
                        bk.messagetext(wnd, txt)
        except:
            pass
    
    def BKC_OnOpenMail(mailid: str) -> None:
        # このスクリプトをbkstartupに置くと、メールを開くたびにここが実行される
        try:
            log.debug(mailid)
            xmailer(Becky.Mail(mailid))
        except Exception as e:
            log.error(e)
    
    if "bkstartup." not in __name__:
        # 開発時はこのファイルを PlugIns\beckypy\ に置き、Python Console から
        #   runscript("beckpy_xmailer.py")
        # とすることでここが実行される
        # 常駐実行するときはこのファイルを PlugIns\beckpy\bkstartup\ に移動する
        try:
            # ここに開発時に実行したい処理を記述
            xmailer(Becky().curmail)
        except Exception as e:
            log.error(e)
        finally:
            # logをcloseしないと、再実行したときにlogが増える
            log.close()
else:
    raise ImportError("このスクリプトは Becky! Ver.2.85.01 以上が必要です")
