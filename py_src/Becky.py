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
            rdate: datetime = datetime.fromtimestamp(0)
            size: int = 0xffffffff
            color: int = 0
            subject: str = ""
            frm: str = ""
            to: str = ""
            def __init__(self, s: str):
                if "\t" not in s:
                    if bka.GetSize(s) != 0xffffffff:
                        self._rawdata = s
                        self.id = s
                        self.status = bka.GetStatus(s)
                        self.size = bka.GetSize(s)
                        msg = email.message_from_string(bka.GetHeader(self.id), policy=policy.default)
                        self.sdate = email.utils.parsedate_to_datetime(msg["date"])
                        self.subject = msg["subject"]
                        self.frm = msg["from"]
                        self.to = msg["to"]
                        return
                self._rawdata = s
                a = s.strip().split("\t")
                if len(a) == 9:
                    self.id = a[0]
                    self.status = int(a[1], 16)
                    self.sdate = datetime.fromtimestamp(int(a[2]))
                    self.rdate = datetime.fromtimestamp(int(a[3]))
                    self.size = int(a[4])
                    self.color = int(a[5], 16)
                    self.subject = a[6]
                    self.frm = a[7]
                    self.to = a[8]
                elif bka.GetSize(s) != 0xffffffff:
                    self.id = s
                    self.status = bka.GetStatus(s)
                    self.size = bka.GetSize(s)
                else:
                    raise ValueError
            @property
            def email(self):
                return email.message_from_bytes(bka.GetSource(self.id), policy=policy.default)
            def write(self, value: email) -> None:
                bka.SetSource(self.id, value.as_bytes())



        @dataclass
        class Folder:
            #ID <TAB> 名前 <TAB> 種類 <TAB> 階層 <TAB> 件数 <TAB> 未読数
            id: str = ""
            name: str = ""
            type: str = ""
            level: int = -1
            count: int = -1
            unread: int = -1
            def __init__(self, s: str):
                if "\t" not in s:
                    if s[-4:] == ".mb\\":
                        for x in bka.GetFolderList("").split("\n"):
                            if len(x.strip()) > 0:
                                if x.split("\t")[0] == s:
                                    s = x
                                    break
                    elif ".mb\\" in s:
                        for x in bka.GetFolderList(s[0:s.index(".mb\\")+4]).split("\n"):
                            if len(x.strip()) > 0:
                                if x.split("\t")[0] == s:
                                    s = x
                                    break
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
                    raise ValueError
            @property
            def mail(self) -> list:
                mail = []
                for s in bka.GetMailList(self.id, 0).split("\n"):
                    if len(s.strip()) > 0:
                        mail.append(Becky.Mail(s))
                return mail
            @property
            def displayname(self) -> str:
                return bka.GetFolderDisplayName(self.id)


        @dataclass
        class Mailbox(Folder):
            def __init__(self, s: str):
                super().__init__(s)
            
            @property
            def folder(self) -> list:
                fol = []
                for s in bka.GetFolderList(self.id).split("\n"):
                    if len(s.strip()) > 0:
                        fol.append(Becky.Folder(s))
                return fol


        def __init__(self):
            self.logger = logger.Logger()
        
        @property
        def mailbox(self) -> list:
            mb = []
            for s in bka.GetFolderList("").split("\n"):
                if len(s.strip()) > 0:
                    mb.append(Becky.Mailbox(s))
                    self.logger.debug(f"Add Mailbox {mb[-1].id}")
            return mb
        
        def __del__(self):
            self.logger.close()
        
        @property
        def becky_version(self) -> str:
            return bka.GetVersion()
        
        @property
        def plugin_version(self) -> str:
            return bka.PLUGIN_VERSION
        
        @property
        def version(self) -> tuple:
            return (self.plugin_version, self.becky_version)
        
        def command(self, wnd: int, cmd: str) -> None:
            bka.Command(wnd, cmd)
        
        @property
        def windowhandles(self) -> tuple:
            return bka.GetWindowHandle()
        
        @property
        def datafolder(self) -> str:
            return bka.GetDataFolder()
        
        @property
        def tempfolder(self) -> str:
            return bka.GetTempFolder()
        
        def tempfilename(self, ext: str) -> str:
            return bka.GetTempFileName(ext)
        
        def messagetext(self, hwnd: int, msg: str) -> None:
            bka.SetMessageText(hwnd, msg)
        
        def connect(self, bcon: bool) -> bool:
            return bka.Connect(bcon)
        
        @property
        def uilanguage(self) -> str:
            return bka.GetUILanguage()
        
        def dpi(self, hwnd: int = 0) -> int:
            return bka.GetDpi(hwnd)
        
        @property
        def curmailbox(self) -> Becky.Mailbox:
            return Becky.Mailbox(bka.GetCurrentMailBox())
        
        @curmailbox.setter
        def curmailbox(self, value: Becky.Mailbox) -> None:
            bka.SetCurrentMailBox(value.id)
        
        @property
        def curfolder(self) -> Becky.Folder:
            return Becky.Folder(bka.GetCurrentFolder())
        
        @curfolder.setter
        def curfolder(self, value: Becky.Folder) -> None:
            bka.SetCurrentFolder(value.id)
        
        @property
        def curmail(self) -> Becky.Mail:
            return Becky.Mail(bka.GetCurrentMail())
        
        @curmail.setter
        def curmail(self, value: Becky.Mail) -> None:
            bka.SetCurrentMail(value.id)
        
        
        
else:
    raise ImportError("このライブラリは Becky! Ver.2.85.01 以上が必要です")

