----------------------------------------------------------------------
# beckpy 専用ライブラリ(Becky.py)リファレンス

* Becky! Ver.2.85.01以上必須です


----------------------------------------------------------------------
## 使用例

### インタラクティブコンソール

```python
>>> from Becky import Becky, MailStatus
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
from Becky import Becky, MailStatus
bk = Becky()
mail = bk.curmail
mail = Becky.Mail(bka.GetCurrentMail()) ←メールIDからも生成可
```

### プロパティ
#### id
- 型 - str
- メールID
#### status
- 型 - MailStatus
- 状態
    - READ - 既読
    - FORWARDED - 転送済み
    - REPLIED - 返信済み
    - ATTACHMENT - 添付あり
    - PARTIAL - 分割メール
    - REDIRECT - リダイレクト
    - FLAGGED - フラグ付き
    - HTML - HTMLメール
    - TOME - Toが自分宛て
    - CCME - Ccに自分宛て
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
- 色（COLORREF） BGRで 0x000000～0xFFFFFF
- 代入するとメールの色が変わります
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
#### header
- 型 - email.message.EmailMessage
- メールのヘッダのみをPython標準ライブラリemailの email.message.EmailMessage オブジェクトで返します
- 巨大なメールをemailで得ると遅いので、本文の必要がないときはこちらを使う方が早いです
#### charset
- 型 - tuple
- メールのcharsetを (codepage: int, charset: str) の tuple で返します
- 例：(932, 'ISO-2022-JP')、(65001, 'UTF-8')、...
#### flag
- 型 - bool
- メールのフラグ
- 代入するとメールのフラグを変更できます
#### folder
- 型 - Becky.Folder
- そのメールのフォルダを返します
#### datadir
- 型 - str
- そのメールのファイル実体があるディレクトリを返します

### メソッド
#### write(email) -> None
- 引数
    - email - email.message.EmailMessageオブジェクト
- 戻り値
    - なし
- emailオブジェクトからas_bytes()を呼んで、bka.GetSourceでそのメールに上書きします
#### jump() -> None
- 引数
    - なし
- 戻り値
    - なし
- そのメールにジャンプします
#### setsel(sel: bool) -> None
- 引数
    - sel - bool
- 戻り値
    - なし
- そのメールの選択状態を変更します(Trueのとき選択)
#### processmail(action: int, param: str) -> None
- 引数
    - action - 動作
        - bka.ACTION_COLORLABEL (1) カラーラベルを付ける
        - bka.ACTION_SETFLAG (2) フラグを付ける
        - bka.ACTION_SOUND (3) 音を鳴らす
        - bka.ACTION_RUNEXE (4) プログラムを実行する
        - bka.ACTION_REPLY (5) 返信する
        - bka.ACTION_FORWARD (6) 転送する
    - param - 動作のパラメーター
        - bka.ACTION_COLORLABEL: 色のコード(BGR)を16進数で(例: 0088FF)
        - bka.ACTION_SETFLAG: "F" でフラグを付ける。"R" で既読にする。
        - bka.ACTION_SOUND: サウンドファイルの名前
        - bka.ACTION_RUNEXE: 実行するコマンドライン。%1 は、メール全体を
                             入れたファイルのパスに置き換わります。
                             プログラムが終わるまで、Becky! は応答しなく
                             なることに注意してください。
        - bka.ACTION_REPLY: テンプレートのファイルのパス（拡張子なし） 例：#Reply\MyReply
        - bka.ACTION_FORWARD: テンプレートのファイルのパス（拡張子なし）＋ "*" ＋ 転送先のアドレス
                              例：#Forward\MyForward*mail@address（テンプレートあり）、
                                 *mail@address（テンプレートなし）
- 戻り値
    - なし
- 説明
    - bka.ProcessMail() をそのままラッパーした関数です
    - 指定したメールに、振り分けの動作を行います。
#### setstatus(iset: int, ireset: int) -> int
- 引数
    - iset - 付ける状態のフラグ
    - ireset - 外す状態のフラグ
- 戻り値
    - メールの新しい状態のフラグ
- 説明
    - 変えられるのは次のフラグだけです。ほかのフラグは無視します。
        - MailStatus.READ 既読
        - MailStatus.FORWARDED 転送済み
        - MailStatus.REPLIED 返信済み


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
#### mailbox
- 型 - Becky.Mailbox
- そのフォルダのメールボックスを返します
#### datadir
- 型 - str
- そのフォルダの実体があるディレクトリを返します

### メソッド
#### jump() -> None
- 引数
    - なし
- 戻り値
    - なし
- そのフォルダにジャンプします
#### appendmessage(data: bytes) -> bool
- 引数
    - data - 足すメール（RFC 822 の形式）
- 戻り値
    - True - 成功
    - False - 失敗 ※成功しても常にFalseが返ってくる？？
- 説明
    - 指定したフォルダーにメールを足します。
    - 例：
    ```python
    folder = bk.curfolder
    folder.appendmessage(b"From: me\r\nTo: you\r\n\r\nThis is a test.\r\n")
    ```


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
#### mailbox
- 型 - Becky.Mailbox
- 自分自身を返します
#### datadir
- 型 - str
- そのメールボックスの実体があるディレクトリを返します

### メソッド
#### jump() -> None
- 引数
    - なし
- 戻り値
    - なし
- そのメールボックスにジャンプします


----------------------------------------------------------------------
## Becky.Composeクラス

メール作成ウィンドウを扱うクラスです。

- 自分でメール作成ウィンドウを作成するとき
```python
compose = bk.compose("mailto:test@example.com")
msg = compose.email
        :
```

- コールバックから作成するとき
```python
def BKC_OnOpenCompose(hwnd: int, nmode: int) -> None:
    compose = Becky.Compose(hwnd)
    msg = compose.email
           :
```

### プロパティ
#### charset
- 型 - tuple
- 作成メールのcharsetを (codepage: int, charset: str) の tuple で返します
- 例：(932, 'ISO-2022-JP')、(65001, 'UTF-8')、...
#### email
- 型 - email.message.EmailMessage
- 作成メールをPython標準ライブラリemailの email.message.EmailMessage オブジェクトで返します
#### header
- 型 - email.message.EmailMessage
- 作成メールのヘッダのみをPython標準ライブラリemailの email.message.EmailMessage オブジェクトで返します
- メール作成ウィンドウのheaderは特定のヘッダしか返さないようなので、使うことはないでしょう

### メソッド
#### write(email) -> None
- 引数
    - email - email.message.EmailMessageオブジェクト
- 戻り値
    - なし
- emailオブジェクトからas_bytes()を呼んで、bka.CompGetSourceでその作成メールに上書きします
- 必ず落ちる？？
#### gettext() -> tuple
- 引数
    - なし
- 戻り値
    - (body: str, mimetype: str) のtuple
        - body - 作成中のメールの本文
        - mimetype - 本文の MIME タイプ（例："text/plain"）
- 説明
    - 作成中のメールの本文のパートを取り出します。
#### settext(mode: int, text: str) -> None
- 引数
    - mode - セットするモード
        - -1: 今の本文の先頭に挿入します。
        - -2: 今の本文の先頭に一時的に挿入します。
        - 0: 今の本文を置き換えます。
        - 1: 今の本文の最後に足します。
        - 2: 今の本文の最後に一時的に足します。
    - text - 設定する文字列
- 戻り値
    - なし
- 説明
    - 作成中のメールの本文を設定します。
#### attachfile(attachfile: str, mimetype: str = "") -> None
- 引数
    - attachfile - 添付するファイルのフルパス
    - mimetype - ファイルの MIME タイプ。空文字でもかまいません。
- 戻り値
    - なし
- 説明
    - 作成中のメールに、指定したファイルを添付します。
#### getselectedtext() -> str
- 引数
    - なし
- 戻り値
    - 作成画面で選んでいる文字列
- 説明
    - 作成中のメールで利用者が選んでいる文字列を返します。
      テキストのエディターでも HTML のエディターでも使えます。
      HTML のエディターでは、HTML のタグを除いた文字列を返します。
#### replaceselection(text: str, flag: int) -> bool
- 引数
    - text - 入れる文字列
    - flag - 1: HTML のエディターで、text を HTML として入れます。
             0: text をテキストとして入れます。
- 戻り値
    - 成功したら True。
      作成画面が見つからないとき、読み取り専用のとき、テキストのエディター
      で矩形選択をしているときは FALSE。
- 説明
    - 作成中のメールで選んでいる文字列を text で置き換えます。
      選んでいなければ、カーソルの位置に入れます。
      テキストのエディターでも HTML のエディターでも使えます。
      改行は CRLF でも LF でもかまいません。
      テキストのエディターでは、メールの文字コードで表せない文字は "?" になります。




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
- beckpyプラグインのバージョンを返します
#### version
- 型 - tuple
- (plugin_version, becky_version) を返します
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
- 現在のメールボックスを返します。代入すると現在のメールボックスを変更します
#### curfolder
- 型 - Becky.Folder
- 現在のフォルダを返します。代入すると現在のフォルダを変更します
#### curmail
- 型 - Becky.Mail
- 現在のメールを返します。代入すると現在のメールを変更します

### メソッド
#### command(wnd: int, cmd: str) -> None
- 引数
    - wnd - ウィンドウハンドル
    - cmd - コマンド文字列
- 戻り値
    - なし
- 説明
    - BeckyAPI Commandを呼びます
    - Becky! のコマンドを実行します。使えるコマンドの名前は、Becky! の
      「全般的な設定」の「ショートカットキー」タブにあります。
#### tempfilename(ext: str = "tmp") -> str
- 引数
    - ext - 一時ファイルの拡張子
- 戻り値
    - 一時ファイル名
- 説明
    - BeckyAPI GetTempFileNameを呼びます。指定した拡張子(ext)で一時ファイル名を返します
    - 一時フォルダーの中で、ほかと重ならない一時ファイルの名前を取り出します。
      名前を返すだけで、ファイルは作りません。
#### messagetext(wnd: int, msg: str) -> None
- 引数
    - wnd - ウィンドウハンドル
    - msg - メッセージ文字列
- 戻り値
    - なし
- 説明
    - BeckyAPI SetMessageTextを呼びます。
    - 対象のウィンドウのステータスバーに、指定した文字列を表示します。
#### connect(b: bool) -> bool
- 引数
    - b - True(接続)かFalse(切断)
- 戻り値
    - True - 成功
    - False - 失敗
- 説明
    - BeckyAPI Connectを呼びます
    - 今のメールボックスの設定で、インターネットに接続・切断します。
      利用者がダイヤルアップを使う設定にしているときは、自動ダイヤルの
      働きをします。LAN で接続しているときは、何もしません。
      Connect(False) で必ず回線が切れるとは限りません。切れるかどうかは、
      利用者の設定とその時の状況によります。
#### dpi(wnd: int) -> int
- 引数
    - wnd - ウィンドウハンドル(0でメインウィンドウ)
- 戻り値
    - ウィンドウの DPI（Windows の GetDpiForWindow() が返す値）。
      hWnd が 0 かウィンドウでないときは、Becky! が画面に使っている
      DPI（Becky! を起動したときの画面の DPI）。
- 説明
    - BeckyAPI GetDpiを呼びます
    - 96 が 100%、120 が 125%、144 が 150%、192 が 200% です。
      ダイアログ、フォント、画像の大きさを合わせるときに使ってください。
#### jump(value) -> None
- 引数
    - value - 飛び先
- 戻り値
    - なし
- 説明
    - valueで示すメールボックス/フォルダ/メールにジャンプします(Becky.MailなどのクラスでもメールID等でも可)
    - 例: m = bk.curmail のとき、bk.jump(m) と m.jump() と bk.jump(m.id) は全て同じ動作になる(メールボックスでもフォルダでも)
#### nextunread(bshift: bool, bctrl: bool) -> bool
- 引数
    - bshift - 正順(False)、逆順(True)
    - bctrl - スクロール(False)、スクロールせずに次(True)
- 戻り値
    - なし
- 説明
    - BeckyAPI の NextUnreadを呼びます。基本的に常にTrueを返しますが、Ctrl+Spaceのときだけ次ジャンプしなかったらFalseを返します。
#### movemessages(folder, mailset: str, copy: bool = False) -> int
- 引数
    - folder - メールの移動先のフォルダー。フォルダーIDでもBecky.Folderでも可
    - mailset - 1 つ以上のメールの ID（"|" で区切る）
    - copy - True なら、移動せずにコピーします。
- 戻り値
    - 移動・コピーできたメールの数
- 説明
    - BeckyAPI の MoveMessages を呼びます
    - 指定したメールを、指定したフォルダーに移します。
      複数のメールを指定するときは、メールの ID を "|" で区切ります。
#### moveselectedmessages(folder, copy: bool = False) -> bool
- 引数
    - folder - メールの移動先のフォルダー。フォルダーIDでもBecky.Folderでも可
    - copy - True なら、移動せずにコピーします。
- 戻り値
    - True - 成功
    - False - 失敗
- 説明
    - BeckyAPI の MoveSelectedMessages を呼びます
    - 選ばれているメールを、指定したフォルダーに移します。
#### getspecifiedheader(header: str) -> str
- 引数
    - header - 取り出すヘッダーの項目。例："From"、"Subject"
- 戻り値
    - 今のメールの、指定したヘッダーの内容
- 説明
    - BeckyAPI の GetSpecifiedHeader を呼びます
    - 今のメールの、指定したヘッダーの項目のデータを取り出します。
#### setspecifiedheader(header: str, data: str) -> None
- 引数
    - header - 取り出すヘッダーの項目。例："From"、"Subject"
    - data - 設定するデータ
- 戻り値
    - なし
- 説明
    - BeckyAPI の SetSpecifiedHeader を呼びます
    - 今のメールの、指定したヘッダーの項目にデータを設定します。
#### gettext() -> str
- 引数
    - なし
- 戻り値
    - (body: str, mimetype: str) のtuple
        - body - 今のメールの本文
        - mimetype - 本文の MIME タイプ（例："text/plain"）
- 説明
    - BeckyAPI の GetText を呼びます
    - 今のメールの本文のパートを取り出します。デコードした文字列です。
      上の関数と違い、今のメールにしか使えません
#### settext(mode: int, text: str) -> None
- 引数
    - mode - セットするモード
        - -1: 今の本文の先頭に挿入します。
        - -2: 今の本文の先頭に一時的に挿入します。
        - 0: 今の本文を置き換えます。
        - 1: 今の本文の最後に足します。
        - 2: 今の本文の最後に一時的に足します。
    - text - 設定する文字列
- 戻り値
    - なし
- 説明
    - BeckyAPI の SetText を呼びます
    - 今のメールの本文を設定します。
#### getselectedtext(wnd: int = 0) -> str
- 引数
    - wnd - 予約されています。0を指定してください。
- 戻り値
    - メインウィンドウのメッセージビューで選ばれている文字列
- 説明
    - BeckyAPI の GetSelectedText を呼びます
    - 利用者がメインウィンドウのメッセージビューで選んでいる文字列を
      取り出します。メールをテキストで表示しているときと、HTML を
     「Edge (WebView2)」のエンジンで表示しているときに使えます。
     「IE (Trident)」のエンジンや、別のウィンドウで開いたメールでは
      使えません。
      ほかの関数と違い、内部では UTF-16 で文字列を扱うので、システム
      のコードページで表せない文字も失われません。
      改行は CRLF のことも LF のこともあります。
    - メールを WebView2 で表示しているときは、Becky! はスクリプトで選択
      範囲を取り出し、ウィンドウのメッセージを処理しながら、結果を最大
      1 秒待ちます。この関数は、コマンドのコールバックの中など、メインの
      （UI の）スレッドからだけ呼んでください。呼んでいる間に、ほかの
      ウィンドウのメッセージが処理されることがあるので注意してください。
#### selecttext(text: str, index: int = 0, flag: int = 0) -> bool
- 引数
    - text - 探す文字列
    - index - 何番目の一致を選ぶか。0 が最初の一致です。
    - flag - 1: 大文字と小文字を区別します、0: 区別しません
- 戻り値
    - 見つけて選んだら True。見つからなければ False。
- 説明
    - BeckyAPI の SelectText を呼びます
    - メインウィンドウのメッセージビューで文字列を探して選び、そこが見える
      ようにスクロールします。bka.GetSelectedText と同じく、テキストで
      表示しているときと、「Edge (WebView2)」のエンジンで HTML を表示して
      いるときに使えます。
    - テキストの表示では、1 行の中だけを探します。HTML の表示では、太字
      などの書式をまたぐ文字列も見つかりますが、スクリプトとスタイルの
      中は探しません。
    - WebView2 で表示しているときは、結果を最大 1 秒待ちます
#### getselectedmails() -> str
- 引数
    - なし
- 戻り値
    - メール一覧で選んでいるメールの ID を "|" でつないだ文字列。
      選んでいるメールが無ければ空文字
- 説明
    - BeckyAPI の GetSelectedMails を呼びます
    - この文字列は MoveMessages() にそのまま渡せます。
#### compose(url: str) -> int
- 引数
    - url - 新しいメールに渡す "mailto:" の URL（例："mailto:mail@address"）
- 戻り値
    - 作成ウィンドウのハンドル
- 説明
    - BeckyAPI の ComposeMail を呼びます
    - RFC 2368 で定義されている "mailto" の URL スキームを使えます。
    - 次のヘッダーも使えます。Becky! では特別な意味を持ちます。
        - X-Becky-Attachment: 添付するファイルのフルパス
        - X-Becky-Template:   適用するテンプレートのファイルのフルパス
    - 例：
    ```python
    bka.ComposeMail("mailto:mail@address?X-Becky-Attachment=C:\\test.txt")
    ```
    - データに次の文字が含まれるときは、URL エンコードしてください。
        - %、?、&、=、~、0x20 以下の文字
        - 例：
        ```python
        bka.ComposeMail("mailto:Name%20<mail@address>")
        ```
#### messagebox(hwnd: int, msg: str, caption: str, cmd: int) -> int
- BeckyAPIではありませんがWindowsAPIのMessageBoxを呼びます
  詳細は[Microsoftのページ](https://learn.microsoft.com/ja-jp/windows/win32/api/winuser/nf-winuser-messagebox)を参照してください。
- ダイアログが閉じられるまでスクリプトの動作が止まるので注意してください
- 例:
```python
bk.messagebox(0, "処理終了", "beckpy", bka.MB_ICONINFORMATION or bka.MB_OK)
```
- 戻り値
    - どう閉じられたか(bka.IDOK等で判定できます)
#### showmessage(msg) -> int
- BeckyAPIではありませんが上記のmessageboxを以下の形式で呼びます
- bk.messagebox(self.windowhandles[0], str(msg), "beckpy", bka.MB_OK or bka.MB_ICONINFORMATION)
- お手軽にオブジェクトの中身を確認したいときに使ってください


