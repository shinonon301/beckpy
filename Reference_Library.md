----------------------------------------------------------------------
# beckpy 専用ライブラリ(Becky.py)リファレンス

* Becky! Ver.2.85.01以上必須です


----------------------------------------------------------------------
## 使用例

### インタラクティブコンソール

```python
>>> from Becky import Becky
>>> bk = Becky()
>>> for mailbox in bk.mailboxes:
...   print(mailbox.id)
...
XXXXXXXX.mb\
XXXXXXXX.mb\
XXXXXXXX.mb\
>>> for folder in bk.mailboxes[0].folders:
...   print(folder.name)
...
受信箱
送信箱
  :
>>> fol = bk.mailboxes[0].folders[10]
>>> fol
Becky.Folder(id='XXXXXXXX.mb\\hogehoge', name='hogehoge', type='normal', level=2, count=100, unread=0)
>>> for mail in fol.mails:
...   print(mail.subject)
...
こんにちは
Re: こんにちは
Re: Re: こんにちは
    :
>>> bk.curfolder
Becky.Folder(id='XXXXXXXX.mb\\hogehoge', name='hogehoge', type='normal', level=2, count=100, unread=0)
>>> mail = bk.curfolder.mails[0]
>>> mail
Becky.Mail(id='XXXXXXXX.mb\\hogehoge\\?nnnnnnnn', status=mmmm, …)
>>> mail.subject
こんにちは
>>> msg = mail.email
>>> msg
<email.message.EmailMessage object at 0xXXXXXXXX>
>>> msg["X-Test"] = "hogehoge"
>>> mail.write(msg)
>>> bka.GetHeader(mail.id)
'Return-Path: ～～～\r\nX-Test: hogehoge\r\n\r\n'
```

### スクリプト

```python
from Becky import Becky
bk = Becky()
cnt = 0
for mail in bk.curfolder.mails:  # 現在のフォルダーの全メールを検索
    plain_part = mail.email.get_body(preferencelist=("plain",)) # メールのPlainPartを得る
    if plain_part:
        if "よろしく" in plain_part.get_content():  # PlainPartに"よろしく"が含まれていれば
            print(mail.sdate, mail.subject) # 送信日時と件名を表示し
            cnt += 1 # カウンタをプラス
print(f"総数 {cnt}件") # 最後に総件数を表示
```


----------------------------------------------------------------------
## Becky.Mailクラス

メールを扱うクラスです。

```python
from Becky import becky
bk = Becky()
mail = bk.curmail
mail = Becky.Mail(bka.GetCurrentMail()) ←メールIDからも生成可
```

### プロパティ
#### id
- 型 - str
- メールID
#### status
- 型 - int
- 状態
#### sdate
- 型 - datetime
- 送信日時
#### rdate
- 型 - datetime
- 受信日時(メールIDから生成した時は未セット)
#### size
- 型 - int
- メールサイズ
#### color
- 型 - int
- 色
#### subject
- 型 - str
- メール題名
#### frm
- 型 - str
- メール差出人
#### to
- 型 - str
- メール宛先
#### email
- 型 - email.message.EmailMessage
- メールをPython標準ライブラリemailの email.message.EmailMessage オブジェクトで返します

### メソッド
#### write(email)
- 引数
    - email - email.message.EmailMessageオブジェクト
- 戻り値
    - なし
- emailオブジェクトからas_bytes()を呼んで、bka.GetSourceでそのメールに上書きします
#### jump()
- 引数
    - なし
- 戻り値
    - なし
- そのメールにジャンプします


----------------------------------------------------------------------
## Becky.Folderクラス

フォルダーを扱うクラスです

```python
from Becky import becky
bk = Becky()
folder = bk.curfoler
folder = Becky.Folder(bka.GetCurrentFolder()) ←フォルダIDからも生成可
```

### プロパティ
#### id
- 型 - str
- フォルダID
#### name
- 型 - str
- フォルダ名
#### type
- 型 - str
- 種類("inbox","normal"等)
#### level
- 型 - int
- 階層数
#### count
- 型 - int
- メール件数
#### unread
- 型 - int
- 未読数
#### mails
- 型 - list
- そのフォルダのメール一覧をBecky.Mailのlistで返します
#### displayname
- 型 - str
- メールボックス名を含めた表示名

### メソッド
#### jump()
- 引数
    - なし
- 戻り値
    - なし
- そのフォルダにジャンプします


----------------------------------------------------------------------
## Becky.Mailboxクラス

メールボックスを扱うクラスです。Becky.Folderから継承しています。

```python
from Becky import becky
bk = Becky()
mailbox = bk.curmailbox
mailbox = Becky.Mailbox(bka.GetCurrentMailBox()) ←メールボックスIDからも生成可
mailbox = Becky.Folder(bka.GetCurrentMailbox()) ←Becky.FolderでメールボックスIDから生成したときもメールボックスで作られる
```

### プロパティ
#### id
- 型 - str
- メールボックスID
#### name
- 型 - str
- メールボックス名
#### type
- 型 - str
- 種類(必ず"mailbox")
#### level
- 型 - int
- 階層数(必ず0)
#### count
- 型 - int
- メール件数(必ず0)
#### unread
- 型 - int
- 未読数(必ず0)
#### mail
- 型 - list
- メール一覧(必ず空list)
#### folders
- 型 - list
- そのメールボックスのフォルダー一覧をBecky.Folderのlistで返します
#### displayname
- 型 - str
- 表示名
#### inbox
- 型 - Becky.Folder
- 受信箱
#### outbox
- 型 - Becky.Folder
- 送信箱
#### sent
- 型 - Becky.Folder
- 送信済み
#### draft
- 型 - Becky.Folder
- 草稿
#### reminder
- 型 - Becky.Folder
- リマインダ
#### trash
- 型 - Becky.Folder
- ごみ箱

### メソッド
#### jump()
- 引数
    - なし
- 戻り値
    - なし
- そのメールボックスにジャンプします


----------------------------------------------------------------------
## Beckyクラス

Becky自体を扱うクラスです。BeckyAPIも扱います。

### プロパティ
#### mailboxes
- 型 - list
- メールボックス一覧をBecky.Mailboxのlistで返します
#### becky_version
- 型 - str
- Becky!のバージョンを返します
#### plugin_version
- 型 - str
- プラグインのバージョンを返します
#### version
- 型 - tuple
- (becky_version, plugin_version) を返します
#### windowhandles
- 型 - tuple
- Beckyのメインフレーム、ツリービュー、リストビュー、
  メッセージビューのウィンドウハンドルをtupleで返します
#### datafolder
- 型 - str
- データフォルダを返します
#### tempfolder
- 型 - str
- 一時フォルダを返します
#### uilanguage
- 型 - str
- BeckyAPI GetUILanguage()を返します
#### uijp
- 型 - bool
- BeckyAPI GetUILanguage()が"ja"ならTrue
#### curmailbox
- 型 - Becky.Mailbox
- 現在のメールボックスを返します。セットすると現在のメールボックスを変更します
#### curfolder
- 型 - Becky.Folder
- 現在のフォルダを返します。セットすると現在のフォルダを変更します
#### curmail
- 型 - Becky.Mail
- 現在のメールを返します。セットすると現在のメールを変更します

### メソッド
#### command(wnd: int, cmd: str)
- 引数
    - wnd - ウィンドウハンドル
    - cmd - コマンド文字列
- 説明
    - BeckyAPI Commandを呼びます
#### tempfilename(ext: str)
- 引数
    - ext - 一時ファイルの拡張子
- 説明
    - BeckyAPI GetTempFileNameを呼びます。指定した拡張子(ext)で一時ファイル名を返します
#### messagetext(wnd: int, msg: str)
- 引数
    - wnd - ウィンドウハンドル
    - msg - メッセージ文字列
- 説明
    - BeckyAPI SetMessageTextを呼びます。wndで指定したウィンドウのステータスバーにmsgを表示します
#### connect(b: bool)
- 引数
    - b - True(接続)かFalse(切断)
- 説明
    - BeckyAPI Connectを呼びます
#### dpi(wnd: int)
- 引数
    - wnd - ウィンドウハンドル(0でメインウィンドウ)
- 説明
    - BeckyAPI GetDpiを呼びます
#### jump(value)
- 引数
    - value - 飛び先
- 説明
    - valueで示すメールボックス/フォルダ/メールにジャンプします(Becky.MailなどのクラスでもメールID等でも可)
    - 例: m = bk.curmail のとき、bk.jump(m) と m.jump() と bk.jump(m.id) は全て同じ動作になる(メールボックスでもフォルダでも)
#### nextunread(bshift: bool, bctrl: bool) -> bool
- 引数
    - bshift - 正順(False)、逆順(True)
    - bctrl - スクロール(False)、スクロールせずに次(True)
- 説明
    - BeckyAPI の NextUnreadを呼びます。基本的に常にTrueを返しますが、Ctrl+Spaceのときだけ次ジャンプしなかったらFalseを返します。



