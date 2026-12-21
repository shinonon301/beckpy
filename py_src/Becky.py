# beckpy 専用 Becky API ラッパーライブラリ
# 使い方は https://github.com/shinonon301/beckpy/wiki/Library 参照
#   2026/12 shinonon

import bka
import logger
import os
import email
from email import policy
from dataclasses import dataclass
from datetime import datetime

if bka.GetVersion() >= "2.85.01":
    class Becky:

        @dataclass
        class Mail:
            #メールID <TAB> 状態 <TAB> 送信日時 <TAB> 受信日時 <TAB> サイズ
            #<TAB> 色 <TAB> 件名 <TAB> 差出人 <TAB> 宛先
            id: str = ""
            status: int = 0
            sdate: datetime = datetime.fromtimestamp(0)
            # メールIDから生成したときはrdateはセットされない
            rdate: datetime = datetime.fromtimestamp(0)
            size: int = 0xffffffff
            subject: str = ""
            frm: str = ""
            to: str = ""
            def __init__(self, s: str):
                if "\t" not in s:
                    # メールIDからセット
                    if len(s) == 0:
                        raise ValueError
                    if bka.GetSize(s) != 0xffffffff:
                        self._rawdata = s
                        self.id = s
                        self.status = bka.GetStatus(s)
                        self.size = bka.GetSize(s)
                        msg = email.message_from_string(bka.GetHeader(self.id), policy=policy.default)
                        self.sdate = email.utils.parsedate_to_datetime(msg["date"])
                        # self.rdateはメールIDから生成したときはセットされない
                        self.subject = msg["subject"]
                        self.frm = msg["from"]
                        self.to = msg["to"]
                        return
                # bka.GetMailList()の応答文字列からセット
                self._rawdata = s
                a = s.strip().split("\t")
                if len(a) == 9:
                    self.id = a[0]
                    self.status = int(a[1], 16)
                    self.sdate = datetime.fromtimestamp(int(a[2]))
                    self.rdate = datetime.fromtimestamp(int(a[3]))
                    self.size = int(a[4])
                    #self.color = int(a[5], 16)
                    self.subject = a[6]
                    self.frm = a[7]
                    self.to = a[8]
                elif bka.GetSize(s) != 0xffffffff:
                    self.id = s
                    self.status = bka.GetStatus(s)
                    self.size = bka.GetSize(s)
                else:
                    raise ValueError(f"Not Mail info ({s})");
            @property
            def email(self) -> email.message.EmailMessage:
                return email.message_from_bytes(bka.GetSource(self.id), policy=policy.default)
            @property
            def header(self) -> email.message.EmailMessage:
                return email.message_from_string(bka.GetHeader(self.id), policy=policy.default)
            def write(self, value: email) -> None:
                bka.SetSource(self.id, value.as_bytes())
            def jump(self) -> None:
                bka.SetCurrentMail(self.id)
            def setsel(self, sel: bool) -> None:
                bka.SetSel(self.id, sel)
            def processmail(self, action: int, param: str) -> None:
                bka.ProcessMail(self.id, action, param)
            @property
            def charset(self) -> tuple:
                return bka.GetCharSet(self.id)
            @property
            def color(self) -> int:
                return bka.GetColorLabel(self.id)
            @color.setter
            def color(self, value: int) -> bool:
                return bka.SetColorLabel(self.id, value)
            def setstatus(self, iset: int = 0, ireset: int = 0) -> int:
                return bka.SetStatus(self.id, iset, ireset)
            @property
            def flag(self) -> bool:
                return (self.status & bka.MESSAGE_FLAGGED) != 0
            @flag.setter
            def flag(self, value: bool) -> bool:
                return bka.SetFlag(self.id, value)
            @property
            def folder(self) -> Becky.Folder:
                return Becky.Folder(self.id[0:self.id.index("?")])
            @property
            def datadir(self) -> str:
                return os.path.normpath(os.path.join(bka.GetDataFolder(), self.id[0:self.id.index("?")]))


        @dataclass
        class Folder:
            #ID <TAB> 名前 <TAB> 種類 <TAB> 階層 <TAB> 件数 <TAB> 未読数
            id: str = ""
            name: str = ""
            type: str = ""
            level: int = -1
            count: int = -1
            unread: int = -1
            def __new__(cls, s: str):
                if cls is Becky.Folder and s[-4:].lower() == ".mb\\":
                    return super().__new__(Becky.Mailbox)
                return super().__new__(cls)
            def __init__(self, s: str):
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
                    self.id = a[0]
                    self.name = a[1]
                    self.type = a[2]
                    self.level = int(a[3])
                    self.count = int(a[4])
                    self.unread = int(a[5])
                else:
                    raise ValueError(f"Not Folder info ({s})");
            @property
            def mails(self) -> list[Becky.Mail]:
                mail = []
                for s in bka.GetMailList(self.id, 0).split("\n"):
                    if len(s.strip()) > 0:
                        mail.append(Becky.Mail(s))
                return mail
            @property
            def displayname(self) -> str:
                return bka.GetFolderDisplayName(self.id)
            def jump(self) -> None:
                bka.SetCurrentFolder(self.id)
            def appendmessage(self, mail) -> bool:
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
                return Becky.Mailbox(self.id[0:self.id.lower().index(".mb\\")+4])
            @property
            def datadir(self) -> str:
                return os.path.normpath(os.path.join(bka.GetDataFolder(), self.id))


        @dataclass
        class Mailbox(Folder):
            def __init__(self, s: str):
                super().__init__(s)
            @property
            def folders(self) -> list[Becky.Folder]:
                fol = []
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        fol.append(Becky.Folder(s))
                return fol
            def jump(self) -> None:
                bka.SetCurrentMailBox(self.id)
            @property
            def inbox(self) -> Becky.Folder | None:
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "inbox" in f.type:
                            return f
                return None
            @property
            def outbox(self) -> Becky.Folder | None:
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "outbox" in f.type:
                            return f
                return None
            @property
            def sent(self) -> Becky.Folder | None:
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "sent" in f.type:
                            return f
                return None
            @property
            def draft(self) -> Becky.Folder | None:
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "draft" in f.type:
                            return f
                return None
            @property
            def reminder(self) -> Becky.Folder | None:
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "reminder" in f.type:
                            return f
                return None
            @property
            def trash(self) -> Becky.Folder | None:
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        f = Becky.Folder(s)
                        if "trash" in f.type:
                            return f
                return None


        class Compose():
            def __init__(self, wnd: int):
                self.wnd = wnd
                self._alivecheck()
            
            def _isalive(self) -> bool:
                return (bka.CompGetCharSet(self.wnd)[0] >= 0)
            
            def _alivecheck(self) -> None:
                if not self._isalive():
                    raise RuntimeError(f"Compose Window not exists ({self.wnd})")
            
            @property
            def charset(self) -> tuple:
                self._alivecheck()
                return bka.CompGetCharSet(self.wnd)
            
            @property
            def email(self) -> email.message.EmailMessage:
                self._alivecheck()
                return email.message_from_bytes(bka.CompGetSource(self.wnd), policy=policy.default)
            
            def write(self, value: email) -> None:
                self._alivecheck()
                bka.CompSetSource(self.wnd, value.as_bytes())
            
            @property
            def header(self) -> email.message.EmailMessage:
                self._alivecheck()
                return email.message_from_bytes(bka.CompGetHeader(self.wnd), policy=policy.default)
            
            def gettext(self) -> tuple:
                self._alivecheck()
                return bka.CompGetText(self.wnd)
            
            def settext(self, mode: int, text: str) -> None:
                self._alivecheck()
                bka.CompSetText(self.wnd, mode, text)
            
            def attachfile(self, filename: str, mime: str = "") -> None:
                self._alivecheck()
                bka.CompAttachFile(self.wnd, filename, mime)
            
            def getselectedtext(self) -> str:
                self._alivecheck()
                return bka.CompGetSelectedText(self.wnd)
            
            def replaceselection(self, text: str, flag: int = 0) -> bool:
                self._alivecheck()
                return bka.CompReplaceSelection(self.wnd, text, flag)


        def __init__(self):
            self.log = logger.Logger()
            # 以下のようにloggerを作ると、debugログが出力されなくなります
            #self.log = logger.Logger(conf={"level":"INFO"})
            self.log.info("Start")
        
        def __del__(self):
            self.log.info("del")
            self.log.close()
        
        @property
        def mailboxes(self) -> list[Becky.Mailbox]:
            self.log.debug()
            mb = []
            for s in bka.GetFolderList("").split("\n"):
                if len(s.strip()) > 0:
                    mb.append(Becky.Mailbox(s))
            return mb
        
        @property
        def becky_version(self) -> str:
            self.log.debug()
            return bka.GetVersion()
        
        @property
        def plugin_version(self) -> str:
            self.log.debug()
            return bka.PLUGIN_VERSION
        
        @property
        def version(self) -> tuple:
            self.log.debug()
            return (self.plugin_version, self.becky_version)
        
        def command(self, wnd: int, cmd: str) -> None:
            self.log.debug(wnd, cmd)
            bka.Command(wnd, cmd)
        
        @property
        def windowhandles(self) -> tuple(int, int, int, int) | None:
            self.log.debug()
            return bka.GetWindowHandles()
        
        @property
        def datafolder(self) -> str:
            self.log.debug()
            return bka.GetDataFolder()
        
        @property
        def tempfolder(self) -> str:
            self.log.debug()
            return bka.GetTempFolder()
        
        def tempfilename(self, ext: str) -> str:
            self.log.debug()
            return bka.GetTempFileName(ext)
        
        def messagetext(self, hwnd: int, msg: str) -> None:
            self.log.debug(hwnd, msg)
            bka.SetMessageText(hwnd, msg)
        
        def connect(self, bcon: bool) -> bool:
            self.log.debug(bcon)
            return bka.Connect(bcon)
        
        @property
        def uilanguage(self) -> str:
            self.log.debug()
            return bka.GetUILanguage()
        
        @property
        def uijp(self) -> bool:
            self.log.debug()
            return bka.GetUILanguage() == "ja"
        
        def dpi(self, hwnd: int = 0) -> int:
            self.log.debug()
            return bka.GetDpi(hwnd)
        
        @property
        def curmailbox(self) -> Becky.Mailbox | None:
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
            self.log.debug(fol, mailset, bcopy)
            if isinstance(fol, str):
                return bka.MoveMessages(fol, mailset, bcopy)
            elif isinstance(fol, Becky.Folder):
                return bka.MoveMessages(fol.id, mailset, bcopy)
            else:
                raise TypeError(f"fol is not str/Becky.Folder ({type(fol).__name__})")
        
        def moveselectedmessages(self, fol, bcopy: bool = False) -> bool:
            self.log.debug(fol, bcopy)
            if isinstance(fol, str):
                return bka.MoveSelectedMessages(fol, bcopy)
            elif isinstance(fol, Becky.Folder):
                return bka.MoveSelectedMessages(fol.id, bcopy)
            else:
                raise TypeError(f"fol is not str/Becky.Folder ({type(fol).__name__})")
        
        def getspecifiedheader(self, header: str) -> str:
            self.log.debug(header)
            return bka.GetSpecifiedHeader(header)
        
        def setspecifiedheader(self, header: str, value: str) -> None:
            self.log.debug(header, value)
            bka.SetSpecifiedHeader(header, value)
        
        def gettext(self) -> tuple:
            self.log.debug()
            return bka.GetText()
        
        def settext(self, mode: int, text: str) -> None:
            self.log.debug(mode, text)
            bka.SetText(mode, text)
        
        def getselectedtext(self, hwnd: int = 0) -> str:
            self.log.debug(hwnd)
            return bka.GetSelectedText(hwnd)
        
        def selecttext(self, text: str, index: int = 0, flag: int = 0) -> bool:
            self.log.debug(text, index, flag)
            return bka.SelectText(text, index, flag)
        
        def getselectedmails(self) -> str:
            self.log.debug()
            return bka.GetSelectedMails()
        
        def compose(self, mailto: str) -> Becky.Compose:
            self.log.debug(mailto)
            return Becky.Compose(bka.ComposeMail(mailto))
        
        def messagebox(self, wnd, msg: str, caption: str, type: int) -> int:
            self.log.debug(wnd, msg, caption, type)
            return bka.MessageBox(wnd, str, caption, type)
        
        def showmessage(self, msg) -> int:
            self.log.debug(msg)
            return bka.MessageBox(self.windowhandles[0], str(msg), "beckpy", bka.MB_OK or bka.MB_ICONINFORMATION)
        
else:
    raise ImportError("Becky! Ver.2.85.01 or higher Required")

