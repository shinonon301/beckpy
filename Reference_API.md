----------------------------------------------------------------------
# beckpy Becky API/Callback リファレンス

----------------------------------------------------------------------
## 使用例

```python
  Becky! Internet Mail Version 2.85.01
  Python 3.14.10 (tags/v3.14.10:b703b2c, Oct 25 2026, 17:24:58) [MSC v.1944 32 bit (Intel)]
  Welcome to beckpy ver.0.00.01 console. Type exit() or Ctrl-Z to close.
  >>> bka.GetVersion()
  '2.85.01'
  >>> bka.PLUGIN_VERSION
  '0.00.01'
  >>> bka.GetCurrentMail()
  'XXXXXXXX.mb\\!!!!Inbox\\?NNNNNNNN'
  >>> bka.GetUILanguage()    ←Becky! Ver.2.85.01の最新APIにも対応
  'ja'
```


----------------------------------------------------------------------
## Becky API

基本は[Becky! Plug-In SDK](https://www.rimarts.jp/becky-j.htm#download)の中にある
PlugInSDK-j.txt を参照してください。Hogehoge() という API は bka.Hogehoge()
という形で実行できます。

### システム系

#### bka.GetVersion() -> str
- 引数
    - なし
- 戻り値
    - Becky! のバージョンを返す
    - 例：2.85.00

#### bka.Command(wnd: int, cmd: str) -> None
- 引数
    - wnd(int) - コマンドを実行するウィンドウのハンドル。メインウィンドウのときは 0。
    - cmd(str) - コマンドの名前
- 戻り値
    - なし
- 説明
    - Becky! のコマンドを実行します。使えるコマンドの名前は、Becky! の
      「全般的な設定」の「ショートカットキー」タブにあります。
    - 例：bka.Command(0, "SendReceive")

#### bka.GetWindowHandles() -> tuple
- 引数
    - なし
- 戻り値
    - 以下のtuple
    - (Main: int, Tree: int, List: int, View: int)
    - Main - メインフレームのウィンドウのハンドル
    - Tree - ツリービューのハンドル
    - List - リストビューのハンドル
    - View - メッセージビューのハンドル
- 説明
    - Becky! の主なウィンドウのハンドルを取り出します。

#### bka.RegisterCommand(comment: str, target: int, callback: Callable[[int, int], None]) -> int
- 引数
    - comment(str) - コマンドの短い説明
    - target(int) - コマンドを実行する場所
        - bka.BKC_MENU_MAIN - メインウィンドウのメニューバー
        - bka.BKC_MENU_LISTVIEW - リストビューの右クリックメニュー
        - bka.BKC_MENU_TREEVIEW - ツリービューの右クリックメニュー
        - bka.BKC_MENU_MSGVIEW - メッセージビューの右クリックメニュー
        - bka.BKC_MENU_MSGEDIT - 編集できる状態のメッセージビューの右クリックメニュー
        - bka.BKC_MENU_TASKTRAY - 通知領域（タスクトレイ）のアイコンのメニュー
        - bka.BKC_MENU_COMPOSE - 作成ウィンドウのメニューバー
        - bka.BKC_MENU_COMPEDIT - 作成ウィンドウのエディターの右クリックメニュー
        - bka.BKC_MENU_COMPREF - 作成ウィンドウの参照ビューの右クリックメニュー
    - callback - コールバック関数
        - 以下の形式の関数
        ```python
        def cmdcallback(hwnd: int, lparam: int) -> None:
        ```
            - hwnd - 呼び出したウィンドウハンドル
            - lparam - 下位ワードはメニューのコマンド ID です。上位ワードは予約。
- 戻り値
    - メニューのコマンド ID。これを使ってメニューにコマンドを足します
- 説明
    - 同じコールバック関数を、別々のメニューのコマンド ID に登録できます。
      コールバックが呼ばれたら、lParam の下位ワードを見て、どのコマンドが
      実行されたかを判断してください。
    - BeckyAPI とは違い、comment と target が同じなら、beckpy
      内部で同じコマンドIDを返します。
      なので、動的にコールバック先を変更するようなプログラムは
      しないようにしてください。

#### bka.RegisterUICallback(id: int, callback: Callable[[int, int], int]) -> int
- 引数
    - id(int) - メニューのコマンド ID
    - callback - コールバック関数
        - 以下の形式の関数
        ```python
        def uicallback(hwnd: int, lparam: int) -> int:
        ```
            - hwnd - 呼び出したウィンドウハンドル
            - lparam - 下位ワードはメニューのコマンド ID です。上位ワードは予約。
        - 戻り値には、次のフラグを組み合わせて返します。
            - bka.BKMENU_CMDUI_DISABLED - メニュー項目を灰色にし、コマンドは呼ばれません。
            - bka.BKMENU_CMDUI_CHECKED - メニュー項目にチェックを付けます。
- 戻り値
    - 成功 - 渡したメニューのコマンド ID
    - 失敗 - 0xffffffff:メニューのコマンド ID が正しくない
- 説明
    - 同じコールバック関数を、別々のメニューのコマンド ID に登録できます。
      コールバックが呼ばれたら、lParam の下位ワードを見て、どのメニュー
      項目の更新かを判断してください。
    - CmdUIProc の例：
    ```python
    def uicallback(hwnd: int, lparam: int) -> int:
        result = 0;
        if """メニュー項目を無効にしたいとき""":
            result += bka.BKMENU_CMDUI_DISABLED
        if """メニュー項目にチェックを付けたいとき""":
            result += bka.BKMENU_CMDUI_CHECKED
        return result
    ```

#### bka.GetDataFolder() -> str
- 引数
    - なし
- 戻り値
    - Becky! のデータのフォルダーのフルパス
- 説明
    - Becky! が今使っているデータのフォルダーのパスを取り出します。
      メールボックスのフォルダー（XXXXXXXX.mb）は、このフォルダーの中にあります。

#### bka.GetTempFolder() -> str
- 引数
    - なし
- 戻り値
    - Becky! が使っている一時フォルダーのフルパス
- 説明
    - プラグインが使える一時フォルダーを取り出します。
      一時ファイルは、このフォルダーに作ることを強くお勧めします。
      Becky! は終了するときに、ここのファイルを自動的に削除します
      （ただし、自分で削除するほうが常に望ましいです）

#### bka.GetTempFileName(ext: str = 'tmp') -> str
- 引数
    - ext(str) - 作りたい一時ファイルの拡張子
- 戻り値
    - 一時ファイルのフルパス
- 説明
    - 一時フォルダーの中で、ほかと重ならない一時ファイルの名前を取り出します。
      名前を返すだけで、ファイルは作りません。
    - 例:
    ```python
    with open(bka.GetTempFileName("txt"), "w") as f:
        f.write(～)
    ```

#### bka.SetMessageText(wnd: int, msg: str)
- 引数
    - wnd(int) - 対象の作成ウィンドウのハンドル。メインウィンドウのときは0
    - msg(str) - ステータスバーに表示する文字列
- 戻り値
    - None
- 説明
    - 対象のウィンドウのステータスバーに、指定した文字列を表示します。

#### bka.Connect(bConnect: bool = True) -> bool
- 引数
    - bConnect - Trueでインターネットに接続、False で切断
- 戻り値
    - True - 成功
    - False - 失敗
- 説明：
    - 今のメールボックスの設定で、インターネットに接続・切断します。
      利用者がダイヤルアップを使う設定にしているときは、自動ダイヤルの
      働きをします。LAN で接続しているときは、何もしません。
      Connect(False) で必ず回線が切れるとは限りません。切れるかどうかは、
      利用者の設定とその時の状況によります。
    - 例：
    ```python
    bka.Connect(True)
    # オンラインの処理をする
    bka.Connect(False)
    ```

#### bka.GetUILanguage() -> str
- 引数
    - なし
- 戻り値
    - 画面の表示言語。"ja"（日本語）か "en"（英語）。
- 説明
    - Becky! のメニューやダイアログの言語を返します。表示言語の設定
      （「全般的な設定」→「高度」）と Windows の設定で決まります。
       プラグインの画面を同じ言語で表示するときに使ってください。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.GetDpi(wnd: int = 0) -> int
- 引数
    - wnd - ウィンドウハンドル。0でもかまいません。
- 戻り値
    - ウィンドウの DPI（Windows の GetDpiForWindow() が返す値）。
      hWnd が 0 かウィンドウでないときは、Becky! が画面に使っている
      DPI（Becky! を起動したときの画面の DPI）。
- 説明
    - 96 が 100%、120 が 125%、144 が 150%、192 が 200% です。
      ダイアログ、フォント、画像の大きさを合わせるときに使ってください。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.PLUGIN_VERSION -> str
- BeckyAPIではありませんがプロパティとして宣言されています
- 戻り値
    - beckpyプラグインのバージョンを返す
    - 例：0.00.01

#### bka.MessageBox(hwnd: int, msg: str, caption: str, cmd: int) -> int
- BeckyAPIではありませんがWindowsAPIのMessageBoxを呼びます
  詳細は[Microsoftのページ](https://learn.microsoft.com/ja-jp/windows/win32/api/winuser/nf-winuser-messagebox)を参照してください。
- ダイアログが閉じられるまでスクリプトの動作が止まるので注意してください
- 例:
```python
bka.MessageBox(0, "処理終了", "beckpy", bka.MB_ICONINFORMATION or bka.MB_OK)
```
- 戻り値
    - どう閉じられたか(bka.IDOK等で判定できます)

#### bka.startup() -> dict
- BeckyAPIではありませんが、beckpy内部のbkstartupフォルダ内のスクリプト読み込み状況を返します
- 戻り値
    - "モジュール名": ["読み込まれたコールバック関数名"のlist] 形式の dict
    - デフォルトインストール時の bkstartup に beckpy_sample.py
      だけがあるときの戻り値は以下になります
      (beckpy_sample.pyは全てのコールバックを備えているため)
    ```
    {'bkstartup.beckpy_sample': ['BKC_OnStart', 'BKC_OnExit', 'BKC_OnMenuInit', 'BKC_OnOpenFolder', 'BKC_OnOpenMail', 'BKC_OnEveryMinute', 'BKC_OnOpenCompose', 'BKC_OnOutgoing', 'BKC_OnKeyDispatch', 'BKC_OnRetrieve', 'BKC_OnSend', 'BKC_OnFinishRetrieve', 'BKC_OnDragDrop', 'BKC_OnBeforeFilter2', 'BKC_OnFolderChanged']}
    ```
    - この戻り値を変更してもstartupスクリプト実行には影響しません

#### bka.reloadstartup(name: str = "") -> bool
- BeckyAPIではありませんが、beckpy内部のbkstartupスクリプトの再読み込みを行います
- 引数
    - name - モジュール名
        - 再読込するモジュール名
          空文字や省略なら、全モジュールを再読み込み
          (メニューの「Startupスクリプトを再読み込み」と同じ)
- 戻り値
    - True - 再読み込み成功
    - False - 再読み込み失敗(または該当するモジュール名なし)

#### bka.callback() -> list
- BeckyAPIではありませんが、beckpy内部のbka.RegisterCommand()の登録状況を返します
- 戻り値
    - [[コマンドID, target, コマンドの短い説明]のlist]
        - コマンドID - RegisterCommandで戻ってきたコマンドID
        - target - RegisterCommandするときに指定したtarget
        - コマンドの短い説明 - RegisterCommandするときに指定したcomment
    - この戻り値を変更してもコマンドコールバック動作には影響しません

#### bka.uicallback() -> list
- BeckyAPIではありませんが、beckpy内部のbka.RegisterUICallback()の登録状況を返します
- 戻り値
    - [コマンドIDのlist]
    - 
    - この戻り値を変更してもコマンドUIコールバック動作には影響しません


### メールボックス管理系

#### bka.GetCurrentMailBox() -> str
- 引数
    - なし
- 戻り値
    - 今のメールボックスの ID。データのフォルダーの中の、メールボックスの
      フォルダーの名前です（XXXXXXXX.mb\）。

#### bka.SetCurrentMailBox(mailbox: str) -> None
- 引数
    - mailbox - メールボックスの ID
- 戻り値
    - なし
- 説明
    - 今のメールボックスを切り替えます。


### フォルダー管理系

#### bka.GetCurrentFolder() -> str
- 引数
    - なし
- 戻り値
    - 今のフォルダーの ID。フォルダーのパスの一部です
      （XXXXXXXX.mb\!!!!Inbox\）。

#### bka.SetCurrentFolder(folder: str) -> None
- 引数
    - folder - フォルダーの ID
- 戻り値
    - なし
- 説明
    - 今のフォルダーを切り替えます。

#### bka.GetFolderDisplayName(folder: str) -> str
- 引数
    - folder - フォルダーの ID
- 戻り値
    - フォルダーの表示名
- 説明
    - フォルダーの ID を表示名に変換します。
    - 例：XXXXXXXX.mb\!!!!Inbox\ --> [Mailbox1]受信箱

#### bka.GetFolderList(mailbox: str = '') -> str
- 引数
    - mailbox - メールボックスの ID、または空文字
- 戻り値
    - メールボックスかフォルダーを 1 行に 1 つずつ並べた文字列
- 説明
    - mailboxが空文字なら、すべてのメールボックスを返します。
    - メールボックスの ID（GetCurrentMailBox() が返すものと同じ形）を
      渡すと、そのメールボックスの中のフォルダーを、フォルダーツリーと
      同じ順にすべて返します。まだ読み込んでいない下のフォルダーは、先に
      読み込みます。
    - 各行は CR+LF で終わり、タブで区切った 6 つの欄があります
    - ID \t 名前 \t 種類 \t 階層 \t 件数 \t 未読数
        - ID
            - メールボックスかフォルダーの ID。ほかの API の関数に渡せます
        - 名前
            - フォルダーツリーに表示される名前（メールボックスはメール
              ボックスの名前）
        - 種類
            - "mailbox"、"inbox"、"outbox"、"sent"、"draft"、"reminder"、
              "trash"、"normal"、"query"（検索結果）、"agents"、"topic"、
              "remote" のどれか。IMAP のフォルダーには ",imap" が付きます。
              例："inbox,imap"
        - 階層
            - メールボックスは 0。メールボックスの直下のフォルダーは 1、
              その下は 2、のように増えます。
        - 件数、未読数
            - フォルダーのメールの数と未読のメールの数。メールボックスは
              常に 0 です。
    - 欄の中のタブと改行は空白にします。
- 互換性
    - Becky! Ver.2.85.01 以降


### 受信メール系

#### bka.GetCurrentMail() -> str
- 引数
    - なし
- 戻り値
    - 今のメールの ID。フォルダーの ID ＋ "?" ＋ 一意の 16 進数です
      （XXXXXXXX.mb\!!!!Inbox\?1234ABCD）。
      今のメールが無いときは空の文字列（""）。

#### bka.SetCurrentMail(mailid: str) -> None
- 引数
    - mailid - 選ぶメールの ID
- 戻り値
    - なし
- 説明
    - 指定したメールにフォーカスを移します。

#### bka.GetNextMail(start: int, selected: bool) -> tuple
- 引数
    - start - 次のメールを探し始める位置。最初に呼ぶときは -1。
    - selected - True なら、選ばれているメールだけを探します。
- 戻り値
    - (index, mailid) の tuple
    - index - 見つかったメールの位置。次に呼ぶときに start に渡します。
      もう見つからないときは -1。
    - mailid - 見つかったメールのID
- 説明
    - 例：選ばれているメールを数える
    ```python
    n = -1
    nSelected = 0
    while True:
        n = bka.GetNextMail(n, True))[0]
        if n == -1:
            break
        nSelected += 1
    print(f"{nSelected} items are selected")
    ```

#### bka.SetSel(mailid: str, sel: bool) -> None
- 引数
    - mailid - 選ぶ・選択を外すメールの ID
    - sel - Trueで選択、Falseで選択を外す
- 戻り値
    - なし
- 説明
    - 指定したメールを選ぶか、選択を外します。

#### bka.AppendMessage(folder: str, data: bytes) -> bool
- 引数
    - folder - メールを足すフォルダーの ID
    - data - 足すメール（RFC 822 の形式）
- 戻り値
    - True - 成功
    - False - 失敗
- 説明
    - 指定したフォルダーにメールを足します。
    - 例：
    ```python
    folder = bka.GetCurrentFolder()
    bka.AppendMessage(folder, b"From: me\r\nTo: you\r\n\r\nThis is a test.\r\n")
    ```

#### bka.NextUnread(shift: bool = False, ctrl: bool = False) -> bool
- 引数
    - shift - True なら、今のメールを上にスクロールします。Shift+Space キーを押したときと同じです。
    - ctrl - True なら、今のメールを既読にして、すぐに次の未読のメールを表示します。Ctrl+Space キーを押したときと同じです。
- 戻り値
    - 常にTrue
- 説明
    - Space キーを押して未読のメールを読んでいくときと同じ動作をします。
- 互換性
    - Becky! Ver.2.05 以降

#### bka.MoveMessages(folder: str, mailset: str, copy: bool = False) -> int
- 引数
    - folder - メールの移動先のフォルダーの ID
    - mailset - 1 つ以上のメールの ID（"|" で区切る）
    - copy - True なら、移動せずにコピーします。
- 戻り値
    - 移動・コピーできたメールの数
- 説明
    - 指定したメールを、指定したフォルダーに移します。
      複数のメールを指定するときは、メールの ID を "|" で区切ります。
- 互換性
    - Becky! Ver.2.50 以降

#### bka.MoveSelectedMessages(folder: str, copy: bool = False) -> bool
- 引数
    - folder - メールの移動先のフォルダーの ID
    - copy - True なら、移動せずにコピーします。
- 戻り値
    - True - 成功
    - False - 失敗
- 説明
    - 選ばれているメールを、指定したフォルダーに移します。

#### bka.GetStatus(mail: str) -> int
- 引数
    - mail - メールの ID
- 戻り値
    - メールの状態を表すフラグ。次のフラグの組み合わせです。
        - bka.MESSAGE_READ(0x00000001) 既読
        - bka.MESSAGE_FORWARDED(0x00000002) 転送済み
        - bka.MESSAGE_REPLIED(0x00000004) 返信済み
        - bka.MESSAGE_ATTACHMENT(0x00000008) 添付ファイルがある
        - bka.MESSAGE_PARTIAL(0x00000100) message/partial のメールの一部
        - bka.MESSAGE_REDIRECT(0x00000200) リダイレクトされたメール（Resent- のヘッダーがある）

#### bka.SetStatus(mail: str, iset: int = 0, ireset: int = 0) -> int
- 引数
    - mail - メールの ID
    - iset - 付ける状態のフラグ
    - ireset - 外す状態のフラグ
- 戻り値
    - メールの新しい状態のフラグ
- 説明
    - 変えられるのは次のフラグだけです。ほかのフラグは無視します。
        - bka.MESSAGE_READ 既読
        - bka.MESSAGE_FORWARDED 転送済み
        - bka.MESSAGE_REPLIED 返信済み
- 互換性
    - Becky! Ver.2.00.06 以降

#### bka.ProcessMail(mail: str, action: int, param: str) -> None
- 引数
    - mail - メールの ID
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
    - 指定したメールに、振り分けの動作を行います。
- 互換性
    - Becky! Ver.2.40.00 以降

#### bka.GetCharSet(mail: str) -> tuple
- 引数
    - mail - メールの ID。今のメールの時は空文字
- 戻り値
    - (codepage: int, charset: str) のtuple
        - codepage - ANSI のコードページ
        - charset - 文字コード（charset）の名前
- 説明
    - 指定したメールの文字コードを取り出します。
    - 例：(932, 'ISO-2022-JP')、(65001, 'UTF-8')、...

#### bka.GetSource(mail: str) -> bytes
- 引数
    - mail - メールの ID。今のメールの時は空文字。
             今のメールが SetSource("TEMP", ...) で設定した一時的な
             内容を表示しているときは、GetSource("") は一時的な
             内容のソースを、GetSource(メールの ID) は元のメールの
             ソースを返します。
- 戻り値
    - メールのソース（RFC 822 の形式）。メールが見つからないときは空文字。
- 説明
    - 指定したメールのソース全体を取り出します。デコードはしません。

#### bka.SetSource(mail: str, source: bytes) -> None
- 引数
    - mail - メールの ID。今のメールの時は空文字。
             "TEMP" を指定すると、今のメールに一時的にソースを設定します。
             利用者がほかのメールを選ぶと、変更は捨てられます。
    - source - 設定するソース（RFC 822 の形式）
- 戻り値
    - なし
- 説明
    - 指定したメールのソースを置き換えます。今のデータはすべて上書きされます。

#### bka.GetSize(mail: str) -> int
- 引数
    - mail - メールの ID。今のメールの時は空文字。
- 戻り値
    - メールの大きさ（バイト）。mail が正しくないときや、大きさが取れなかったときは 0xffffffff。
- 説明
    - 指定したメールの大きさを取り出します。
- 互換性
    - Becky! Ver.2.43.00 以降

#### bka.GetHeader(mail: str) -> str
- 引数
    - mail - メールの ID。今のメールの時は空文字。
- 戻り値
    - メールのヘッダー
- 説明
    - 指定したメールのヘッダーを取り出します。デコードした文字列です。

#### bka.GetSpecifiedHeader(header: str) -> str
- 引数
    - header - 取り出すヘッダーの項目。例："From"、"Subject"
- 戻り値
    - 今のメールの、指定したヘッダーの内容
- 説明
    - 今のメールの、指定したヘッダーの項目のデータを取り出します。
    - Becky! Ver.2.85.01 以降では、内部で自動的に完全上位互換の BKA_GetSpecifiedHeaderW が使われます

#### bka.SetSpecifiedHeader(header: str, data: str) -> None
- 引数
    - header - 取り出すヘッダーの項目。例："From"、"Subject"
    - data - 設定するデータ
- 戻り値
    - なし
- 説明
    - 今のメールの、指定したヘッダーの項目にデータを設定します。

#### bka.GetText() -> str
- 引数
    - なし
- 戻り値
    - (body: str, mimetype: str) のtuple
        - body - 今のメールの本文
        - mimetype - 本文の MIME タイプ（例："text/plain"）
- 説明
    - 今のメールの本文のパートを取り出します。デコードした文字列です。
      上の関数と違い、今のメールにしか使えません
    - Becky! Ver.2.85.01 以降では、内部で自動的に完全上位互換の BKA_GetTextW が使われます

#### bka.GetSelectedText(wnd: int = 0) -> str
- 引数
    - wnd - 予約されています。0を指定してください。
- 戻り値
    - メインウィンドウのメッセージビューで選ばれている文字列
- 説明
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
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.SetText(mode: int, text: str) -> None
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
    - 今のメールの本文を設定します。
    - Becky! Ver.2.85.01 以降では、内部で自動的に完全上位互換の BKA_SetTextW が使われます

#### bka.GetMailList(folder: str, flag: int = 0) -> None
- 引数
    - folder - フォルダーのID
    - flag - 予約。0 を渡してください。
- 戻り値
    - フォルダーのメールを 1 行に 1 通ずつ並べた文字列。
    - フォルダーが見つからないとき、またはメールボックス、検索結果、エージェント、トピック、リモートのフォルダーのときは空文字
- 説明
    - フォルダーのメールを返します。GetNextMail() と違い、そのフォルダー
      をメール一覧に表示している必要はありません（必要なら Becky! が
      読み込みます）。削除したメールは返しません。IMAP のフォルダーは、
      手元にあるメールだけを返します。
    - 各行は CR+LF で終わり、タブで区切った 9 つの欄があります：
    - メールID \t 状態 \t 送信日時 \t 受信日時 \t サイズ
          \t 色 \t 件名 \t 差出人 \t 宛先
        - メールID - メールの ID。ほかの API の関数に渡せます
        - 状態 - メールの状態（16 進）。GetStatus() が返す値と同じです。
        - 送信日時、受信日時 - メールの日付と受信した日時。
          time_t の値（1970-01-01 00:00:00 UTC からの秒数）を 10 進で書きます。
        - サイズ - メールのサイズ（バイト、10 進）
        - 色 - カラーラベル（COLORREF、16 進）
        - 件名、差出人、宛先 - メール一覧に表示されるもの。デコード済み
    - 欄の中のタブと改行は空白にします。
      メールの多いフォルダーでは長い文字列になります（数万通で数 MB）。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.SelectText(text: str, index: int = 0, flag: int = 0) -> bool
- 引数
    - text - 探す文字列
    - index - 何番目の一致を選ぶか。0 が最初の一致です。
    - flag - 1: 大文字と小文字を区別します、0: 区別しません
- 戻り値
    - 見つけて選んだら True。見つからなければ False。
- 説明
    - メインウィンドウのメッセージビューで文字列を探して選び、そこが見える
      ようにスクロールします。bka.GetSelectedText と同じく、テキストで
      表示しているときと、「Edge (WebView2)」のエンジンで HTML を表示して
      いるときに使えます。
    - テキストの表示では、1 行の中だけを探します。HTML の表示では、太字
      などの書式をまたぐ文字列も見つかりますが、スクリプトとスタイルの
      中は探しません。
    - WebView2 で表示しているときは、結果を最大 1 秒待ちます
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.GetSelectedMails() -> str
- 引数
    - なし
- 戻り値
    - メール一覧で選んでいるメールの ID を "|" でつないだ文字列。
      選んでいるメールが無ければ空文字
- 説明
    - GetNextMail() と違い、選んでいるメールをまとめて返します。
      この文字列は MoveMessages() にそのまま渡せます。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.GetColorLabel(mail: str) -> int
- 引数
    - mail - メールのID
- 戻り値
    - メールのカラーラベル（COLORREF）。カラーラベルが無ければ 0。
      メールが見つからなければ 0xffffffff。
- 説明
    - メールのカラーラベルを返します。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.SetColorLabel(mail: str, color: int = 0) -> bool
- 引数
    - mail - メールのID
    - color - カラーラベル（COLORREF）。0 で外します。
- 戻り値
    - 成功したら True。メールが見つからなければ False。
- 説明
    - メール一覧のカラーラベルのメニューと同じように、
      メールにカラーラベルを付けます。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.SetFlag(mail: str, flag: bool) -> bool
- 引数
    - mail - メールのID
    - flag - True でフラグを付け、False で外します。
- 戻り値
    - 成功したら True。メールが見つからなければ False。
- 説明
    - メール一覧のメニューと同じように、メールのフラグを付ける・外します。
      IMAP のフォルダーでは、バックグラウンドでサーバーにも反映します。
      GetStatus() はフラグを bka.MESSAGE_FLAGGED で返します。


### 送信メール系

#### bka.ComposeMail(url: str) -> int
- 引数
    - url - 新しいメールに渡す "mailto:" の URL（例："mailto:mail@address"）
- 戻り値
    - 作成ウィンドウのハンドル
- 説明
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

#### bka.CompGetCharSet(wnd: int) -> tuple
- 引数
    - wnd - 作成ウィンドウのハンドル
- 戻り値
    - (codepage: int, charset: str) のtuple
        - codepage - ANSI のコードページ
        - charset - 文字コード（charset）の名前
- 説明
    - 作成中のメールの文字コードを取り出します。
    - 例：(932, 'ISO-2022-JP')、(65001, 'UTF-8')、...

#### bka.CompGetSource(wnd: int) -> bytes
- 引数
    - wnd - 作成ウィンドウのハンドル
- 戻り値
    - メールのソース（RFC 822 の形式）
- 説明
    - 作成中のメールのソース全体を取り出します。

#### bka.CompSetSource(wnd: int, source: bytes) -> None
- 引数
    - wnd - 作成ウィンドウのハンドル
    - source - 設定するソース（RFC 822 の形式）
- 戻り値
    - なし
- 説明
    - 作成中のメールのソースを置き換えます。今のデータはすべて上書きされます。
    - 別スレッドから書き換えると落ちる？？

#### bka.CompGetHeader(wnd: int) -> bytes
- 引数
    - wnd - 作成ウィンドウのハンドル
- 戻り値
    - 作成中のメールのヘッダー
- 説明
    - 作成中のメールのヘッダーを取り出します。

#### bka.CompGetSpecifiedHeader(wnd: int, header: str) -> str
- 引数
    - wnd - 作成ウィンドウのハンドル
    - header - 取り出すヘッダーの項目。例："From"、"Subject"
- 戻り値
    - 指定したヘッダーの内容
- 説明
    - 作成中のメールの、指定したヘッダーの項目のデータを取り出します。
    - Becky! が内部で使う "X-Becky-" のヘッダーは、普通は取り出せません。
      例外は "X-Becky-Ref" で、返信や転送のメールの元のメールを表します。
      メールの ID と似ていますが、区切りに "?" ではなく ">" を使います。
        - 例：X-Becky-Ref: XXXXXXXX.mb\!!!!Inbox\>1234ABCD

#### bka.CompSetSpecifiedHeader(wnd: int, header: str, data: str) -> None
- 引数
    - wnd - 作成ウィンドウのハンドル
    - header - 設定するヘッダーの項目
    - data - 設定するデータ
- 戻り値
    - なし
- 説明
    - 作成中のメールの、指定したヘッダーの項目にデータを設定します。

#### bka.CompGetText(wnd: int) -> tuple
- 引数
    - wnd - 作成ウィンドウのハンドル
- 戻り値
    - (body: str, mimetype: str) のtuple
        - body - 作成中のメールの本文
        - mimetype - 本文の MIME タイプ（例："text/plain"）
- 説明
    - 作成中のメールの本文のパートを取り出します。

#### bka.CompSetText(wnd: int, mode: int, text: str) -> None
- 引数
    - wnd - 作成ウィンドウのハンドル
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

#### bka.CompAttachFile(wnd: int, attachfile: str, mimetype: str) -> None
- 引数
    - wnd - 作成ウィンドウのハンドル
    - attachfile - 添付するファイルのフルパス
    - mimetype - ファイルの MIME タイプ。空文字でもかまいません。
- 戻り値
    - なし
- 説明
    - 作成中のメールに、指定したファイルを添付します。

#### bka.CompGetSelectedText(wnd: int) -> str
- 引数
    - wnd - 作成ウィンドウのハンドル
- 戻り値
    - 作成画面で選んでいる文字列
- 説明
    - 作成中のメールで利用者が選んでいる文字列を返します。
      テキストのエディターでも HTML のエディターでも使えます。
      HTML のエディターでは、HTML のタグを除いた文字列を返します。
- 互換性
    - Becky! Ver.2.85.01 以降

#### bka.CompReplaceSelection(wnd: int, text: str, flag: int) -> str
- 引数
    - wnd - 作成ウィンドウのハンドル
    - text - 入れる文字列
    - flag - 1: HTML のエディターで、text を HTML として入れます。
             0: text をテキストとして入れます。
- 戻り値
    - 成功したら True。
      作成画面が見つからないとき、読み取り専用のとき、テキストのエディター
      で矩形選択をしているときは FALSE。
- 説明
    - 作成中のメールで選んでいる文字列を lpText で置き換えます。
      選んでいなければ、カーソルの位置に入れます。
      テキストのエディターでも HTML のエディターでも使えます。
      改行は CRLF でも LF でもかまいません。
      テキストのエディターでは、メールの文字コードで表せない文字は "?" になります。
- 互換性
    - Becky! Ver.2.85.01 以降


### データ変換系

#### bka.ISO_2022_JP(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - Shift_JIS を ISO-2022-JP に、またはその逆に変換します。

#### bka.ISO_2022_KR(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - EUC-KR を ISO-2022-KR に、またはその逆に変換します。

#### bka.HZ_GB2312(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - GB2312 を HZ-GB-2312 に、またはその逆に変換します。

#### bka.ISO_8859_2(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - Windows-1250 を ISO-8859-2 に、またはその逆に変換します。

#### bka.EUC_JP(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - Shift_JIS を EUC-JP に、またはその逆に変換します。

#### bka.UTF_7(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - マルチバイト（ANSI）の文字列を UTF-7 に、またはその逆に変換します。

#### bka.UTF_8(src: bytes, encode: bool) -> bytes
- 引数
    - src - 元の文字列(bytes)
    - encode - True:エンコード、False:デコード
- 戻り値
    - 変換した文字列(bytes)
- 説明
    - マルチバイト（ANSI）の文字列を UTF-8 に、またはその逆に変換します。

#### bka.B64Convert(outfile: str, infile: str, encode: bool) -> bool
- 引数
    - outfile - 出力するファイルのフルパス
    - infile - 入力するファイルのフルパス
    - encode - True:エンコード、False:デコード
- 戻り値
    - True:成功、False:失敗
- 説明
    - バイナリのファイルを Base64 のテキストのファイルに、
      またはその逆に変換します。

#### bka.QPConvert(outfile: str, infile: str, encode: bool) -> bool
- 引数
    - outfile - 出力するファイルのフルパス
    - infile - 入力するファイルのフルパス
    - encode - True:エンコード、False:デコード
- 戻り値
    - True:成功、False:失敗
- 説明
    - バイナリのファイルを Quoted-Printable のテキストのファイルに、
      またはその逆に変換します。

#### bka.MIMEHeader(instr: str, charset: str, encode: bool) -> str
- 引数
    - instr - 元の文字列
    - charset - encodeがTrueのとき:エンコードに使う文字コード(charset)、
                encodeがFalseのとき:空文字
    - encode - True:MIMEエンコード、False:MIMEデコード
- 戻り値
    - (outstr, charset)のtuple
        - outstr - 変換した文字列
        - charset - 文字コード
- 説明
    - ヘッダーの MIME エンコード・デコード（RFC 2047）を行います。


### その他

#### bka.SerializeRcpts(addresses: str) -> str
- 引数
    - addresses - "," で区切ったメールアドレス
- 戻り値
    - ",\r\n " で区切って整えたメールアドレス
- 説明
    - メールアドレスを整え、アドレスのグループを展開します。
    - 例:
  ```python
  addr = bka.SerializeRcpts("mail@address, @\"Group1\"")
  -->
  mail@address,
   member1@of.group1
   member2@of.group1
   member3@of.group1
   member4@of.group1
  ```


----------------------------------------------------------------------
## Becky Callback

サンプルとしてPlugIns\beckpy\bkstartupにbeckpy_sample.pyがあります。
このサンプルから必要なコールバックだけを抜き出して流用するのが良いと思います。
Becky Callbackが呼ばれるのは、PlugIns\beckpy\bkstartupに置いたスクリプトのみです。
Becky!起動時に自動的に読み込まれますが、メインメニューの
ツール→beckpy→Startupスクリプトを再読み込みでも手動で再読み込みができます。

#### BKC_OnStart()
- 引数
    - なし
- 説明
    - Becky!起動時に呼ばれます
    - Becky!起動時には、このコールバックよりも前に少なくともBKC_MENU_MAINの
      BKC_OnMenuInitが呼ばれますので「必ず最初に呼ばれる」とは考えないでください
    - Startupスクリプトを再読み込み時にも、再読み込みしたスクリプトで呼ばれます

#### BKC_OnExit()
- 引数
    - なし
- 説明
    - Becky!終了時に呼ばれます
    - BKC_OnExit が最後に呼ばれるコールバックだとは限りません。
    - Startupスクリプトを再読み込み時にも、既実行スクリプトで呼ばれます

#### BKC_OnMenuInit(hwnd: int, hmenu: int, ntype: int)
- 引数
    - hwnd - メニューを持つウィンドウのハンドル
    - hmenu - メニューのハンドル
    - ntype - メニューの種類
        - bka.BKC_MENU_MAIN - メインウィンドウのメニューバー
        - bka.BKC_MENU_LISTVIEW - リストビューの右クリックメニュー
        - bka.BKC_MENU_TREEVIEW - ツリービューの右クリックメニュー
        - bka.BKC_MENU_MSGVIEW - メッセージビューの右クリックメニュー
        - bka.BKC_MENU_MSGEDIT - 編集できる状態のメッセージビューの右クリックメニュー
        - bka.BKC_MENU_TASKTRAY - 通知領域（タスクトレイ）のアイコンのメニュー
        - bka.BKC_MENU_COMPOSE - 作成ウィンドウのメニューバー
        - bka.BKC_MENU_COMPEDIT - 作成ウィンドウのエディターの右クリックメニュー
        - bka.BKC_MENU_COMPREF - 作成ウィンドウの参照ビューの右クリックメニュー
- 説明
    - Becky! のメニューにプラグインのコマンドを足したいときは、
      このコールバックを実装してください
      (ただし今のところ具体的な実装方法はありません)

#### BKC_OnOpenFolder(folid: str)
- 引数
    - folid - 開いたフォルダーの ID
- 説明
    - フォルダーを開いたときに呼ばれます。
    - フォルダーの ID は、フォルダーの実際のパスの一部です。
      例："1234abcd.mb\!!!!Inbox\"
    - フォルダーの ID は、いくつかの API の関数に渡せます。
    - ID が ".ini" で終わる（大文字・小文字を区別しない）ときは、
      IMAP4 のリモートのフォルダーです。

#### BKC_OnOpenMail(mailid: str)
- 引数
    - mailid - 開いたメールの ID
- 説明
    - メールの ID は、フォルダーの ID ＋ "?" ＋ 一意の 16 進数です。
      例："1234abcd.mb\!!!!Inbox\?5678cdef"
    - メールの ID は、いくつかの API の関数に渡せます。

#### BKC_OnEveryMinute()
- 引数
    - なし
- 説明
    - 1 分ごとに呼ばれます。

#### BKC_OnOpenCompose(hwnd: int, nmode: int)
- 引数
    - hwnd - メール作成ウィンドウのHandle
    - nmode - メール作成ウィンドウを開いたモード
        - bka.COMPOSE_MODE_COMPOSE1 - 新規
        - bka.COMPOSE_MODE_COMPOSE2 - 返信アドレスから作成
        - bka.COMPOSE_MODE_COMPOSE3 - 選択したメールアドレスから
        - bka.COMPOSE_MODE_TEMPLATE - テンプレートから作成
        - bka.COMPOSE_MODE_REPLY1 - 返信
        - bka.COMPOSE_MODE_REPLY2 - 全員に返信
        - bka.COMPOSE_MODE_REPLY3 - 選択したアドレスに返信
        - bka.COMPOSE_MODE_FORWARD1 - 転送
        - bka.COMPOSE_MODE_FORWARD2 - リダイレクト
        - bka.COMPOSE_MODE_FORWARD3 - 元メールを添付して転送
- 説明
    - 作成ウィンドウを開いたときに呼ばれます。

#### BKC_OnOutgoing(hwnd: int, nmode: int)
- 引数
    - hwnd - メール作成ウィンドウのHandle
    - nmode - 保存する先
        - 0:送信箱、1:草稿箱、2:リマインダー
- 説明
    - 作成中のメールを保存するときに呼ばれます。
    - 保存を取り消したいときは -1 を返してください。

#### BKC_OnKeyDispatch(hwnd: int, nkey: int, nshift: int)
- 引数
    - hwnd - キーを処理するウィンドウのハンドル。
             メインウィンドウのときは0
    - nkey - <windows.h> で定義されている仮想キーコード
    - nshift - 修飾キーの状態
        - 0x40 = Shift+、0x20 = Ctrl+、0x60 = Shift+Ctrl+、0xfe = Alt+
- 説明
    - キーが押されたときに呼ばれます。
    - このキーに割り当てられたコマンドを実行させたくないときは0以外を返してください。

#### BKC_OnRetrieve(lpmessage: bytes, mailid: str)
- 引数
    - lpmessage - メールのソース全体。"\r\n.\r\n" で終わります。
    - mailid - 新しいメールの ID
- 説明
    - メールを受信してフォルダーに保存したときに呼ばれます。

#### BKC_OnSend(lpmessage: bytes)
- 引数
    - lpmessage - メールのソース全体。最後に余分な CRLF が付きます。
- 説明
    - メールを送信する直前に呼ばれます。
    - プラグインがこのメールを処理し、Becky! が送信する必要が無い
      ときは bka.BKC_ONSEND_PROCESSED を返してください。
      送信の処理が終わると、Becky! はこのメールを送信済みのフォルダーに
      移します。
    - 注意：bka.BKC_ONSEND_PROCESSED を返したときは、このメールを相手に
      届けるのはプラグインの責任です。
    - 送信を取り消したいときは bka.BKC_ONSEND_ERROR を返してください。
      エラーのメッセージは、プラグインが表示してください。
    - 送信を続けるときは 0 を返してください。

#### BKC_OnFinishRetrieve(nnumber: int)
- 引数
    - nnumber - 受信メール数
- 説明
    - 1 回の受信で、すべてのメールを受信し終わったときに呼ばれます。


#### BKC_OnDragDrop(lptgt: str, lpsrc: str, ncount: int, dropeffect: int)
- 引数
    - lptgt
        - ドロップ先のフォルダーの ID。
          '\' が 1 つだけのときは、メールボックスの最上位です。
    - lpsrc
        - フォルダーの ID か、メールの ID。メールの ID が複数の
          ときは '\n'（0x0a）で区切ります。
          '?' を含まないときは、フォルダーの ID です。
    - ncount
        - ドロップされた項目の数。
          メールをドロップしたときは、2 以上になることがあります。
    - dropeffect - ドラッグ＆ドロップの種類
        - 1: コピー、2: 移動、4: リンク(Becky! で振り分けの設定に使います)
- 説明
    - ドラッグ＆ドロップが行われたときに呼ばれます。
    - 既定のドラッグ＆ドロップの動作を取り消したいときは -1 を返してください
    - ほかのプラグインが取り消すことがあるので、既定の動作（コピー・
      移動など）が必ず行われるとは考えないでください。



#### BKC_OnBeforeFilter2(lpmessage: byte, lpmailbox: str)
- 引数
    - lpmessage - メールのソース全体。"\r\n.\r\n" で終わります。
    - lpmailbox - メールを受信しているメールボックスの ID（XXXXXXXX.mb\）
- 説明
    - メールを受信し、振り分けをする直前に呼ばれます。
    - 戻り値は (result:int, action:int, param:str) のtupleです
        - result
            - bka.BKC_FILTER_DEFAULT
                - 利用者の振り分けのルールを適用します。
                  プラグインが何もしないときは、ACTION_NOTHING と
                  一緒にこれを返してください。
            - bka.BKC_FILTER_PASS
                - 返した動作を行い、その後に利用者の振り分けのルールを適用します。
            - bka.BKC_FILTER_DONE
                - 返した動作を行い、利用者の振り分けのルールは適用しません。
            - bka.BKC_FILTER_NEXT
                - 返した動作を行い、プラグインがさらに動作を足せるように、
                  このコールバックをもう一度呼びます。
        - action
            - bka.ACTION_NOTHING - 何もしない
                - paramには空文字を指定 
            - ACTION_MOVEFOLDER - フォルダーに移す
                - paramにはフォルダーIDを指定
                - 例：XXXXXXXX.mb\FolderName\
                - \FolderName\ のように '\' で始めると、
                  メールが属するメールボックスを使います。
            - ACTION_COLORLABEL - カラーラベルを付ける
                - paramには色のコード（BGR）を 16 進数で
                - 例：0088FF
            - ACTION_SETFLAG - フラグを付ける
                - paramには、"F" でフラグを付ける。"R" で既読にする。
            - ACTION_SOUND - 音を鳴らす
                - paramにはサウンドファイルの名前
            - ACTION_RUNEXE - プログラムを実行する
                - paramには実行するコマンドライン。
                  %1 は、メール全体を入れたファイルのパスに置き換わります。
            - ACTION_REPLY - 返信する
                - paramにはテンプレートのファイルのパス（拡張子なし）
                - 例：#Reply\MyReply
            - ACTION_FORWARD - 転送する
                - paramにはテンプレートのファイルのパス（拡張子なし）
                  ＋"*"＋転送先のアドレス
                - 例：#Forward\MyForward*mail@address
                - *mail@address（テンプレートなし）
            - ACTION_LEAVESERVER - サーバーに残す・サーバーから削除する
                - paramには空白で区切った 1 つか 2 つの数字。2 つ目は省略できます。
                - 1つ目　1:サーバーから削除する、0:サーバーに残す
                - 2つ目　1:フォルダーに保存しない、0:フォルダーに保存する(既定)
                - 例: 0 （サーバーに残す）、1 1 （サーバーから削除し、保存しない。つまり「破棄」
            - ACTION_ADDHEADER - メールの先頭に "X-" のヘッダーを足す（プラグインだけの機能）
                - paramには受信したメールの先頭に足す"X-Header: data"。
                - 複数のヘッダーを足すときは CRLF で区切ります。
                - どのヘッダーも "X-" で始めてください。
                - 例："X-Plugindata1: test\r\nX-Plugindata2: test2"

#### BKC_OnFolderChanged(nEvent: int, folderid: str, oldid: str)
- 引数
    - nEvent - 何が変わったか
        - bka.BKC_FOLDER_CONTENTS
            - フォルダーの中身が変わった（メールの
              追加・削除・移動、状態の変化など）。
            - 何が変わったかは知らせません。
              bka.GetMailList() で調べてください。
        - bka.BKC_FOLDER_CREATED
            - フォルダーを作った（コピーした）。
            - 新しいフォルダーは仮の名前で作られ、
              利用者が名前を入力すると
              bka.BKC_FOLDER_RENAMED が続きます。
        - bka.BKC_FOLDER_RENAMED
            - フォルダーの名前を変えた、または移動
              した（ごみ箱への移動を含む）。
        - bka.BKC_FOLDER_DELETED
            - フォルダーを削除した。
    - folderid
        - フォルダーの ID。BKC_FOLDER_DELETED のときは、
          削除する前の ID です。
    - oldid
        - BKC_FOLDER_RENAMED のときは、前の ID。ほかのときは空文字。
- 説明
    - フォルダーの中身が変わったとき、フォルダーを作った・名前を変えた・
      移動した・削除したときに呼ばれます。
    - Becky! は変化を 1 秒ほどためてから、変化ごとに 1 回ずつこの関数を
      呼びます。同じフォルダーの中身の変化は 1 回にまとめます。
      フォルダーの名前を変えたり移動したりすると、その下のフォルダーの
      ID も変わりますが、呼ばれるのはそのフォルダーの分だけです。
      IMAP のフォルダーを作った・名前を変えた・削除したときは呼ばれません。
      中身の変化は知らせます。
    - この関数の中でプラグインが変えたものは、次の回に知らせます。
      Becky! がフォルダーのファイル（「Folder.idx」など）を書くのは、
      変化より後のことがあります（利用者がフォルダーを移ったときなど）。
      書いたときにも BKC_FOLDER_CONTENTS を知らせるので、これらの
      ファイルを直接読むプラグインは、そのフォルダーの最後の通知の後で
      （数秒待ってから、など）読んでください。
    - Becky! Ver.2.85.01 以降。それより前の版では呼ばれません。

#### BKC_OnPlugInSetup() と BKC_OnPlugInInfo()
- beckpy で実装済みで変更できません。

#### BKC_OnRequestResource()、BKC_OnRequestResource2() 
- beckpyでは未実装です。対応予定もありません。


