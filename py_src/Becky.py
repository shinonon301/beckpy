# beckpy 専用 Becky API ラッパーライブラリ
# 使い方は https://github.com/shinonon301/beckpy/wiki/Library 参照
#   2026/12 shinonon

import bka
import logger
import os
import email
from email import policy
from enum import IntFlag, auto
from datetime import datetime

if bka.GetVersion() >= "2.85.01":
    class MailStatus(IntFlag):
        NONE = 0
        READ = bka.MESSAGE_READ
        FORWARDED = bka.MESSAGE_FORWARDED
        REPLIED = bka.MESSAGE_REPLIED
        ATTACHMENT = bka.MESSAGE_ATTACHMENT
        PARTIAL = bka.MESSAGE_PARTIAL
        REDIRECT = bka.MESSAGE_REDIRECT
        FLAGGED = bka.MESSAGE_FLAGGED
        HTML = bka.MESSAGE_HTML
        TOME = bka.MESSAGE_TOME
        CCME = bka.MESSAGE_CCME
    
    class Becky:
        """Beckyオブジェクト"""
        
        class Mail:
            """Becky Mailオブジェクト"""
            def __init__(self, s: str):
                """Becky.Mail生成"""
                self._id = ""
                self._status = MailStatus(0)
                self._sdate = datetime.fromtimestamp(0)
                # メールIDから生成したときはrdateはセットされない
                self._rdate = datetime.fromtimestamp(0)
                self._size = 0xffffffff
                self._subject = ""
                self._frm = ""
                self._to = ""
                if "\t" not in s:
                    # メールIDからセット
                    if len(s) == 0:
                        raise ValueError
                    if bka.GetSize(s) != 0xffffffff:
                        self._rawdata = s
                        self._id = s
                        self._status = MailStatus(bka.GetStatus(s))
                        self._size = bka.GetSize(s)
                        msg = email.message_from_string(bka.GetHeader(self.id), policy=policy.default)
                        self._sdate = email.utils.parsedate_to_datetime(msg["date"])
                        # self.rdateはメールIDから生成したときはセットされない
                        self._subject = msg["subject"]
                        self._frm = msg["from"]
                        self._to = msg["to"]
                        return
                # bka.GetMailList()の応答文字列からセット
                self._rawdata = s
                a = s.strip().split("\t")
                if len(a) == 9:
                    self._id = a[0]
                    self._status = MailStatus(int(a[1], 16))
                    self._sdate = datetime.fromtimestamp(int(a[2]))
                    self._rdate = datetime.fromtimestamp(int(a[3]))
                    self._size = int(a[4])
                    #self.color = int(a[5], 16)
                    self._subject = a[6]
                    self._frm = a[7]
                    self._to = a[8]
                elif bka.GetSize(s) != 0xffffffff:
                    self._id = s
                    self._status = MailStatus(bka.GetStatus(s))
                    self._size = bka.GetSize(s)
                else:
                    raise ValueError(f"Not Mail info ({s})");
            def __repr__(self):
                return f"Becky.Mail(id={self.id})"
            @property
            def id(self) -> str:
                """メールID"""
                return self._id
            @property
            def status(self) -> MailStatus:
                """メールステータス"""
                return self._status
            @property
            def sdate(self) -> int:
                """送信日付"""
                return self._sdate
            @property
            def rdate(self) -> int:
                """受信日付"""
                return self._rdate
            @property
            def size(self) -> int:
                """メールのサイズ(bytes)"""
                return self._size
            @property
            def subject(self) -> int:
                """メールの題名(Subject)"""
                return self._subject
            @property
            def frm(self) -> int:
                """メールの送信者(From)"""
                return self._frm
            @property
            def to(self) -> int:
                """メールの宛先(To)"""
                return self._to
            @property
            def email(self) -> email.message.EmailMessage:
                """メール全体をemail.message.EmailMessageで返す"""
                return email.message_from_bytes(bka.GetSource(self.id), policy=policy.default)
            @property
            def header(self) -> email.message.EmailMessage:
                """メールヘッダのみをemail.message.EmailMessageで返す"""
                return email.message_from_string(bka.GetHeader(self.id), policy=policy.default)
            def write(self, value: email) -> None:
                """指定したemail.message.EmailMessageでメールを上書きする"""
                bka.SetSource(self.id, value.as_bytes())
            def jump(self) -> None:
                """そのメールにジャンプする"""
                bka.SetCurrentMail(self.id)
            def setsel(self, sel: bool) -> None:
                """そのメールの選択状態を変える"""
                bka.SetSel(self.id, sel)
            def processmail(self, action: int, param: str) -> None:
                """メールの振り分けを行う"""
                bka.ProcessMail(self.id, action, param)
            @property
            def charset(self) -> tuple:
                """メールのcharset"""
                return bka.GetCharSet(self.id)
            @property
            def color(self) -> int:
                """メールのカラーラベル(BGR)※変更可"""
                return bka.GetColorLabel(self.id)
            @color.setter
            def color(self, value: int) -> bool:
                return bka.SetColorLabel(self.id, value)
            def setstatus(self, iset: int = 0, ireset: int = 0) -> int:
                """ステータスをセット/リセットする"""
                return bka.SetStatus(self.id, iset, ireset)
            @property
            def flag(self) -> bool:
                """メールのフラグ状態※変更可"""
                return (self.status & bka.MESSAGE_FLAGGED) != 0
            @flag.setter
            def flag(self, value: bool) -> bool:
                return bka.SetFlag(self.id, value)
            @property
            def folder(self) -> Becky.Folder:
                """メールのフォルダを返す"""
                return Becky.Folder(self.id[0:self.id.index("?")])
            @property
            def datadir(self) -> str:
                """そのメールの実体が存在するディレクトリを返す"""
                return os.path.normpath(os.path.join(bka.GetDataFolder(), self.id[0:self.id.index("?")]))


        class Folder:
            """Becky Folderオブジェクト"""
            def __new__(cls, s: str):
                if cls is Becky.Folder and s[-4:].lower() == ".mb\\":
                    return super().__new__(Becky.Mailbox)
                return super().__new__(cls)
            def __init__(self, s: str):
                """Becky.Folder生成"""
                self._id = ""
                self._name = ""
                self._type = ""
                self._level = -1
                self._count = -1
                self._unread = -1
                if "\t" not in s:
                    if len(s) == 0:
                        raise ValueError
                    # メールボックスIDまたはフォルダIDからセット
                    if s[-4:].lower() == ".mb\\":
                        # メールボックスIDからセット
                        for x in bka.GetFolderList("").split("\n"):
                            if len(x.strip()) > 0:
                                if x.split("\t")[0] == s:
                                    s = x
                                    break
                    elif ".mb\\" in s.lower():
                        # フォルダIDからセット
                        for x in bka.GetFolderList(s[0:s.lower().index(".mb\\")+4]).split("\n"):
                            if len(x.strip()) > 0:
                                if x.split("\t")[0] == s:
                                    s = x
                                    break
                # bka.GetFolderList()の応答文字列からセット
                self._rawdata = s
                a = s.strip().split("\t")
                if len(a) == 6:
                    self._id = a[0]
                    self._name = a[1]
                    self._type = a[2]
                    self._level = int(a[3])
                    self._count = int(a[4])
                    self._unread = int(a[5])
                else:
                    raise ValueError(f"Not Folder info ({s})");
            def __repr__(self):
                return f"Becky.Folder(id={self.id})"
            @property
            def id(self) -> str:
                """フォルダーID"""
                return self._id
            @property
            def name(self) -> str:
                """フォルダー名"""
                return self._name
            @property
            def type(self) -> str:
                """タイプ"""
                return self._type
            @property
            def level(self) -> int:
                """階層"""
                return self._level
            @property
            def count(self) -> int:
                """メール数"""
                return self._count
            @property
            def unread(self) -> int:
                """未読数"""
                return self._unread
            @property
            def mails(self) -> list[Becky.Mail]:
                """フォルダー内メール一覧"""
                mail = []
                for s in bka.GetMailList(self.id, 0).split("\n"):
                    if len(s.strip()) > 0:
                        mail.append(Becky.Mail(s))
                return mail
            @property
            def displayname(self) -> str:
                """表示名"""
                return bka.GetFolderDisplayName(self.id)
            def jump(self) -> None:
                """そのフォルダーにジャンプする"""
                bka.SetCurrentFolder(self.id)
            def appendmessage(self, mail) -> bool:
                """そのフォルダーにメールを加える"""
                if isinstance(mail, bytes):
                    return bka.AppendMessage(self.id, mail)
                elif isinstance(mail, mail):
                    return bka.AppendMessage(self.id, mail.as_bytes())
                elif isinstance(mail, Becky.Mail):
                    return bka.AppendMessage(self.id, mail.email.as_bytes())
                else:
                    raise TypeError(f"not bytes/email/Becky.Mail ({type(mail).__name__})")
            @property
            def mailbox(self) -> Becky.Mailbox:
                """そのフォルダーのメールボックスを返す"""
                return Becky.Mailbox(self.id[0:self.id.lower().index(".mb\\")+4])
            @property
            def datadir(self) -> str:
                """そのフォルダーの実体があるディレクトリ名を返す"""
                return os.path.normpath(os.path.join(bka.GetDataFolder(), self.id))


        class Mailbox(Folder):
            """Becky Mailboxオブジェクト"""
            def __init__(self, s: str):
                """Becky.Mailbox生成"""
                super().__init__(s)
            def __repr__(self):
                return f"Becky.Mailbox(id={self.id})"
            @property
            def folders(self) -> list[Becky.Folder]:
                """そのメールボックスのフォルダ一覧を返す"""
                fol = []
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        fol.append(Becky.Folder(s))
                return fol
            def jump(self) -> None:
                """そのメールボックスにジャンプする"""
                bka.SetCurrentMailBox(self.id)
            @property
            def inbox(self) -> Becky.Folder | None:
                """そのメールボックスの受信箱"""
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "inbox" in f.type:
                            return f
                return None
            @property
            def outbox(self) -> Becky.Folder | None:
                """そのメールボックスの送信箱"""
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "outbox" in f.type:
                            return f
                return None
            @property
            def sent(self) -> Becky.Folder | None:
                """そのメールボックスの送信済み"""
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "sent" in f.type:
                            return f
                return None
            @property
            def draft(self) -> Becky.Folder | None:
                """そのメールボックスの草稿箱"""
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "draft" in f.type:
                            return f
                return None
            @property
            def reminder(self) -> Becky.Folder | None:
                """そのメールボックスのリマインダー"""
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "reminder" in f.type:
                            return f
                return None
            @property
            def trash(self) -> Becky.Folder | None:
                """そのメールボックスのゴミ箱"""
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "trash" in f.type:
                            return f
                return None


        class Compose():
            """Becky Composeオブジェクト"""
            def __init__(self, wnd: int):
                """Becky.Compose生成"""
                self.wnd = wnd
                self._alivecheck()
            
            def __repr__(self):
                return f"Becky.Compose(hwnd={self.wnd},alive={self._isalive()})"
            
            def _isalive(self) -> bool:
                """そのメール作成ウィンドウが生きているか"""
                return (bka.CompGetCharSet(self.wnd)[0] >= 0)
            
            def _alivecheck(self) -> None:
                """そのメール作成ウィンドウが生きていなかったらraise"""
                if not self._isalive():
                    raise RuntimeError(f"Compose Window not exists ({self.wnd})")
            
            @property
            def charset(self) -> tuple:
                """そのメール作成ウィンドウのcharset"""
                self._alivecheck()
                return bka.CompGetCharSet(self.wnd)
            
            @property
            def email(self) -> email.message.EmailMessage:
                """そのメール作成ウィンドウのメール全体をemail.message.EmailMessageで返す"""
                self._alivecheck()
                return email.message_from_bytes(bka.CompGetSource(self.wnd), policy=policy.default)
            
            def write(self, value: email) -> None:
                """そのメール作成ウィンドウのメール全体をemail.message.EmailMessageで上書きする"""
                self._alivecheck()
                bka.CompSetSource(self.wnd, value.as_bytes())
            
            @property
            def header(self) -> email.message.EmailMessage:
                """そのメール作成ウィンドウのヘッダのみをemail.message.EmailMessageで返す"""
                self._alivecheck()
                return email.message_from_bytes(bka.CompGetHeader(self.wnd), policy=policy.default)
            
            def gettext(self) -> tuple:
                """そのメール作成ウィンドウの本文を返す"""
                self._alivecheck()
                return bka.CompGetText(self.wnd)
            
            def settext(self, mode: int, text: str) -> None:
                """そのメール作成ウィンドウの本文を上書きする"""
                self._alivecheck()
                bka.CompSetText(self.wnd, mode, text)
            
            def attachfile(self, filename: str, mime: str = "") -> None:
                """そのメール作成ウィンドウに添付ファイルを付加する"""
                self._alivecheck()
                bka.CompAttachFile(self.wnd, filename, mime)
            
            def getselectedtext(self) -> str:
                """そのメール作成ウィンドウの選択中テキストを返す"""
                self._alivecheck()
                return bka.CompGetSelectedText(self.wnd)
            
            def replaceselection(self, text: str, flag: int = 0) -> bool:
                """そのメール作成ウィンドウの選択中テキストを置き換える"""
                self._alivecheck()
                return bka.CompReplaceSelection(self.wnd, text, flag)


        def __init__(self):
            """Beckyオブジェクト生成"""
            self.log = logger.Logger()
            # 以下のようにloggerを作ると、debugログが出力されなくなります
            #self.log = logger.Logger(conf={"level":"INFO"})
            self.log.info("Start")
        
        def __del__(self):
            """Beckyオブジェクト破棄"""
            self.log.info("del")
            self.log.close()
        
        @property
        def mailboxes(self) -> list[Becky.Mailbox]:
            """メールボックス一覧を返す"""
            self.log.debug()
            mb = []
            for s in bka.GetFolderList("").split("\n"):
                if len(s.strip()) > 0:
                    mb.append(Becky.Mailbox(s))
            return mb
        
        @property
        def becky_version(self) -> str:
            """Becky!のバージョンを返す"""
            self.log.debug()
            return bka.GetVersion()
        
        @property
        def plugin_version(self) -> str:
            """beckpyプラグインのバージョンを返す"""
            self.log.debug()
            return bka.PLUGIN_VERSION
        
        @property
        def version(self) -> tuple:
            """Becky!とbeckpyのバージョンをtupleで返す"""
            self.log.debug()
            return (self.plugin_version, self.becky_version)
        
        def command(self, wnd: int, cmd: str) -> None:
            """BeckyAPIのCommandを実行する"""
            self.log.debug(wnd, cmd)
            bka.Command(wnd, cmd)
        
        @property
        def windowhandles(self) -> tuple(int, int, int, int) | None:
            """Becky!メインウィンドウのメイン/ツリー/リスト/メッセージのハンドルを返す"""
            self.log.debug()
            return bka.GetWindowHandles()
        
        @property
        def datafolder(self) -> str:
            """Becky!のデータのフォルダーのフルパスを返す"""
            self.log.debug()
            return bka.GetDataFolder()
        
        @property
        def tempfolder(self) -> str:
            """Becky!が使っている一時フォルダーのフルパスを返す"""
            self.log.debug()
            return bka.GetTempFolder()
        
        def tempfilename(self, ext: str = "tmp") -> str:
            """指定した拡張子の一時ファイルのフルパスを返す"""
            self.log.debug()
            return bka.GetTempFileName(ext)
        
        def messagetext(self, hwnd: int, msg: str) -> None:
            """指対象のウィンドウのステータスバーに、指定した文字列を表示する"""
            self.log.debug(hwnd, msg)
            bka.SetMessageText(hwnd, msg)
        
        def connect(self, bcon: bool) -> bool:
            """今のメールボックスの設定で、インターネットに接続・切断する"""
            self.log.debug(bcon)
            return bka.Connect(bcon)
        
        @property
        def uilanguage(self) -> str:
            """Becky!のメニューやダイアログの言語を返す"""
            self.log.debug()
            return bka.GetUILanguage()
        
        @property
        def uijp(self) -> bool:
            """Becky!の言語が日本かどうか"""
            self.log.debug()
            return bka.GetUILanguage() == "ja"
        
        def dpi(self, hwnd: int = 0) -> int:
            """Becky!ウィンドウのDPIを返す"""
            self.log.debug()
            return bka.GetDpi(hwnd)
        
        @property
        def curmailbox(self) -> Becky.Mailbox | None:
            """現在のメールボックスを返す(代入したらジャンプ)"""
            self.log.debug()
            try:
                return Becky.Mailbox(bka.GetCurrentMailBox())
            except:
                return None
        
        @curmailbox.setter
        def curmailbox(self, value: Becky.Mailbox) -> None:
            self.log.debug()
            bka.SetCurrentMailBox(value.id)
        
        @property
        def curfolder(self) -> Becky.Folder | None:
            """現在のフォルダーを返す(代入したらジャンプ)"""
            self.log.debug()
            try:
                return Becky.Folder(bka.GetCurrentFolder())
            except:
                return None
        
        @curfolder.setter
        def curfolder(self, value: Becky.Folder) -> None:
            self.log.debug(value)
            bka.SetCurrentFolder(value.id)
        
        @property
        def curmail(self) -> Becky.Mail | None:
            """現在のメールを返す(代入したらジャンプ)"""
            self.log.debug()
            try:
                return Becky.Mail(bka.GetCurrentMail())
            except:
                return None
        
        @curmail.setter
        def curmail(self, value: Becky.Mail) -> None:
            self.log.debug(value)
            bka.SetCurrentMail(value.id)
        
        def jump(self, value) -> None:
            """指定したメール/フォルダ等にジャンプする(ID文字列/Object指定可)"""
            self.log.debug(value)
            if isinstance(value, str):
                if "?" not in value:
                    if value[-4:].lower() == ".mb\\":
                        bka.SetCurrentMailBox(value)
                    else:
                        bka.SetCurrentFolder(value)
                else:
                    bka.SetCurrentMail(value)
            elif isinstance(value, Becky.Folder):
                bka.SetCurrentFolder(value.id)
            elif isinstance(value, Becky.Mail):
                bka.SetCurrentMail(value.id)
            else:
                raise TypeError(f"not str/Becky.Folder/Becky.Mail ({type(value).__name__})")
        
        def nextunread(self, bshift: bool, bctrl: bool) -> bool:
            """Spaceキーを押して未読のメールを読んでいくときと同じ動作"""
            self.log.debug(bshift, bctrl)
            if bshift == False and bctrl == True:
                # Ctrl+Space のときだけは、実際ジャンプしなかったらFalseが返る
                # これにより while bk.nextunread(False,True): pass; ということができる
                m = bka.GetCurrentMail()
                #self.log.debug(m)
                bka.NextUnread(bshift, bctrl)
                return m != bka.GetCurrentMail()
            else:
                # API仕様通り常にTrueが返る
                return bka.NextUnread(bshift, bctrl)
        
        def movemessages(self, fol, mailset: str, bcopy: bool = False) -> int:
            """指定したメールを、指定したフォルダーに移す"""
            self.log.debug(fol, mailset, bcopy)
            if isinstance(fol, str):
                return bka.MoveMessages(fol, mailset, bcopy)
            elif isinstance(fol, Becky.Folder):
                return bka.MoveMessages(fol.id, mailset, bcopy)
            else:
                raise TypeError(f"fol is not str/Becky.Folder ({type(fol).__name__})")
        
        def moveselectedmessages(self, fol, bcopy: bool = False) -> bool:
            """選ばれているメールを、指定したフォルダーに移す"""
            self.log.debug(fol, bcopy)
            if isinstance(fol, str):
                return bka.MoveSelectedMessages(fol, bcopy)
            elif isinstance(fol, Becky.Folder):
                return bka.MoveSelectedMessages(fol.id, bcopy)
            else:
                raise TypeError(f"fol is not str/Becky.Folder ({type(fol).__name__})")
        
        def getspecifiedheader(self, header: str) -> str:
            """今のメールの、指定したヘッダーの項目のデータを取り出す"""
            self.log.debug(header)
            return bka.GetSpecifiedHeader(header)
        
        def setspecifiedheader(self, header: str, value: str) -> None:
            """今のメールの、指定したヘッダーの項目にデータを設定する"""
            self.log.debug(header, value)
            bka.SetSpecifiedHeader(header, value)
        
        def gettext(self) -> tuple:
            """今のメールの本文のパートを取り出す"""
            self.log.debug()
            return bka.GetText()
        
        def settext(self, mode: int, text: str) -> None:
            """今のメールの本文を設定する"""
            self.log.debug(mode, text)
            bka.SetText(mode, text)
        
        def getselectedtext(self, hwnd: int = 0) -> str:
            """利用者がメインウィンドウのメッセージビューで選んでいる文字列を取り出す"""
            self.log.debug(hwnd)
            return bka.GetSelectedText(hwnd)
        
        def selecttext(self, text: str, index: int = 0, flag: int = 0) -> bool:
            """メインウィンドウのメッセージビューで文字列を探して選び、そこが見えるようにスクロールする"""
            self.log.debug(text, index, flag)
            return bka.SelectText(text, index, flag)
        
        def getselectedmails(self) -> str:
            """選んでいるメール一覧をまとめて返す"""
            self.log.debug()
            return bka.GetSelectedMails()
        
        def compose(self, mailto: str = "") -> Becky.Compose:
            """メール作成ウィンドウを開く"""
            self.log.debug(mailto)
            return Becky.Compose(bka.ComposeMail(mailto))
        
        def messagebox(self, wnd, msg: str, caption: str, type: int) -> int:
            """WindowsAPIのMessageBoxを実行"""
            self.log.debug(wnd, msg, caption, type)
            return bka.MessageBox(wnd, str, caption, type)
        
        def showmessage(self, msg) -> int:
            """WindowsAPIのMessageBoxでメッセージを表示"""
            self.log.debug(msg)
            return bka.MessageBox(self.windowhandles[0], str(msg), "beckpy", bka.MB_OK or bka.MB_ICONINFORMATION)
        
else:
    raise ImportError("Becky! Ver.2.85.01 or higher Required")

