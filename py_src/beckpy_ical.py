import bka
import logger

if bka.GetVersion() < "2.85.01":
    # Becky! Ver.2.85.01より以前の場合(Becky!APIのみ使用)
    # ・icalendarをpipで別途インストールしてください
    #   pip install icalendar
    # 
    # 通常は引数無しで良いと思うが、コンソールでの初期開発時は
    #   log = logger.Logger(conf={"stdout":True})
    # とすると、コンソールにログが出力されるので良いかも
    # また、ログファイルは PowerShell から以下を実行すると、
    # Linuxのようにtailできる
    #   Get-Content ./log_beckpy_ical.log -Wait -Tail 10 -Encoding utf8
    import email
    from email import policy
    log = logger.Logger()
    log.info("Start")
    try:
        # 標準でインストールされていないモジュールをimportするときは
        # このようにすることでログにエラーを残せる
        # (こうしないとなぜスクリプトが実行されないのかが分からない)
        from icalendar import Calendar
    except Exception as e:
        log.error(e)
        log.close()
        exit()
    
    def ical(mailid: str):
        # 添付ファイル付きでサイズが10MB以下のもののみ
        if (mailid != "") and ((bka.GetStatus(mailid)) & 8 != 0) and (bka.GetSize(mailid) < 10e6):
            # emailとしてメールを取り込む
            msg = email.message_from_bytes(bka.GetSource(mailid), policy=policy.default)
            # メールの全パートをチェック
            for part in msg.walk():
                if part.is_multipart():
                    continue
                elif "text/calendar" in part.get_content_type().lower():
                    # text/calendarパートが見つかったら、icalendarとして取り込む
                    cal = Calendar.from_ical(part.get_content())
                    #log.debug(f"{cal}")
                    for component in cal.walk("VEVENT"):
                        summary = component.get("SUMMARY")
                        location = component.get("LOCATION")
                        dtstart = component.get("DTSTART").dt
                        dtend = component.get("DTEND").dt
                        log.debug(summary, location, dtstart, dtend)
                        s = f"{summary} ({location})\n{dtstart.date()} {dtstart.time()}～{dtend.time()}\n\n"
                        # icalendarで取り込んだ情報をテンポラリで現在のメールの最初に書き込む
                        bka.SetText(-2, s)
    
    def BKC_OnOpenMail(mailid: str) -> None:
        try:
            log.debug(mailid)
            ical(mailid)
        except Exception as e:
            log.error(e)
    
    if "bkstartup." not in __name__:
        # 開発時はこのファイルを PlugIns\beckypy\ に置き、Python Console から
        #   runscript("beckpy_ical.py")
        # とすることでここが実行される
        # 常駐実行するときはこのファイルを PlugIns\beckpy\bkstartup\ に移動する
        try:
            # ここに開発時に実行したい処理を記述
            ical(bka.GetCurrentMail())
        except Exception as e:
            log.error(e)
        finally:
            # logをcloseしないと、再実行したときにlogが増える
            log.close()
else:
    # Becky! Ver.2.85.01以降の場合(Beckyライブラリ使用)
    # ・icalendarをpipで別途インストールしてください
    #   pip install icalendar
    #
    # 通常は引数無しで良いと思うが、コンソールでの初期開発時は
    #   log = logger.Logger(conf={"stdout":True})
    # とすると、コンソールにログが出力されるので良いかも
    # また、ログファイルは PowerShell から以下を実行すると、
    # Linuxのようにtailできる
    #   Get-Content ./log_beckpy_ical.log -Wait -Tail 10 -Encoding utf8
    log = logger.Logger()
    log.info("Start")
    try:
        # 標準でインストールされていないモジュールをimportするときは
        # このようにすることでログにエラーを残せる
        # (こうしないとなぜスクリプトが実行されないのかが分からない)
        from icalendar import Calendar
    except Exception as e:
        log.error(e)
        log.close()
        exit()
    import Becky
    
    def ical(mail: Becky.Becky.Mail):
        # 添付ファイル付きでサイズが10MB以下のもののみ
        if (mail.status & bka.MESSAGE_ATTACHMENT != 0) and (mail.size < 10e6):
            # emailとしてメールを取り込む
            msg = mail.email
            # メールの全パートをチェック
            for part in msg.walk():
                log.debug(part.get_content_type())
                if part.is_multipart():
                    continue
                elif "text/calendar" in part.get_content_type().lower():
                    # text/calendarパートが見つかったら、icalendarとして取り込む
                    cal = Calendar.from_ical(part.get_content())
                    #log.debug(f"{cal}")
                    for component in cal.walk("VEVENT"):
                        summary = component.get("SUMMARY")
                        location = component.get("LOCATION")
                        dtstart = component.get("DTSTART").dt
                        dtend = component.get("DTEND").dt
                        log.debug(summary, location, dtstart, dtend)
                        s = f"{summary} ({location})\n{dtstart.date()} {dtstart.time()}～{dtend.time()}\n\n"
                        # icalendarで取り込んだ情報をテンポラリで現在のメールの最初に書き込む
                        bka.SetText(-2, s)
    
    def BKC_OnOpenMail(mailid: str) -> None:
        try:
            log.debug(mailid)
            ical(Becky.Becky.Mail(mailid))
        except Exception as e:
            log.error(e)
    
    if "bkstartup." not in __name__:
        # 開発時はこのファイルを PlugIns\beckypy\ に置き、Python Console から
        #   runscript("beckpy_ical.py")
        # とすることでここが実行される
        # 常駐実行するときはこのファイルを PlugIns\beckpy\bkstartup\ に移動する
        try:
            # ここに開発時に実行したい処理を記述
            ical(Becky.Becky().curmail)
        except Exception as e:
            log.error(e)
        finally:
            # logをcloseしないと、再実行したときにlogが増える
            log.close()

