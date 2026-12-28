# beckpy

Python Plugin for Becky! Internet Mail Ver.2

https://github.com/shinonon301/beckpy/wiki  
https://github.com/shinonon301/beckpy/issues  

----------------------------------------------------------------------
## 概要

beckpy とは Becky! Ver.2 を Python で操作できるようにするプラグインです。
一応 MIT License としていますが、いわゆるフリーソフトとして公開します。
読み方は、「べっきーぱいそん」でも「べっくぱい」でも、好きに読んでください。
これで、Becky!を使っているときの皆さんのちょっとした自動化、メール集計などに
お役立ていただけると幸いです。

[APIリファレンス](https://github.com/shinonon301/beckpy/wiki/API-Callback)  
[ライブラリリファレンス](https://github.com/shinonon301/beckpy/wiki/Library)

### サンプルスクリプト募集中！！！

----------------------------------------------------------------------
## 特徴

* Pythonを使い、Becky!のプラグインAPIをインタラクティブに操作できます
* beckpy専用ラッパーライブラリであるBeckyを使用すると、もっと簡単に扱えるようになります
* Beckyライブラリではメールを Python標準ライブラリである[email](https://docs.python.org/ja/3.14/library/email.html)
  で扱えるので、高度なメール操作が簡単に実現できます
* Python標準ライブラリの tkinter を使えば、簡単な GUI も作成可能です
    - 参考として「現在のフォルダにあるメールから特定の単語が含まれるメールの件数を調べる」
      スクリプトを PlugIns\beckypy\beckpy_count.py に用意しました。
      tkinterを使用した GUI バージョンの beckpy_count_gui.py も用意しました。
      これは簡単すぎる例ですが、Pythonは強力な正規表現も使えますので
      もっと凝ったことも簡単に実現できます。

```python
import Becky
bk = Becky.Becky()
cnt = 0
for mail in bk.curfolder.mail:  # 現在のフォルダーの全メールを検索
    plain_part = mail.email.get_body(preferencelist=("plain",)) # メールのPlainPartを得る
    if plain_part:
        if "よろしく" in plain_part.get_content():  # PlainPartに"よろしく"が含まれていれば
            print(mail.sdate, mail.subject) # 送信日時と件名を表示し
            cnt += 1 # カウンタをプラス
print(f"総数 {cnt}件") # 最後に総件数を表示
```

* Becky! Ver.2.85.01の最新APIに対応(Beckyライブラリは最新API専用)
* コンソール画面では Pygments等を用いた色付けやコード補完が行えます(要別途ライブラリインストール)


----------------------------------------------------------------------
## インストール

* [Python Releases for Windows](https://www.python.org/downloads/windows/)
  から、**Windows Installer (32-bit)** のリンクをクリックしてインストーラを
  ダウンロードしてください。(2026/12現在、Python 3.14.10 で開発)
    - Pythonは必ず**32bit版**を入れてください。Becky!は32bit版アプリなので
      揃えないと動作しません。64bit版 Pythonと共存も可能(後述)ですので、
      怖がらずに入れて問題ありません。
    - インストール時は必ず「Add Python 3.XX to PATH」にチェックを入れてください
      (チェックを入れなくても、python3.dllとpython3xx.dllを
      B2.exeと同じディレクトリに置いても大丈夫のはずです)
* Becky! を終了し、beckpy-X.XX.XX.zip を解凍したファイルを、そのまま Becky! の
  データフォルダ(e.g. C:\Becky!\Yourname)の中の PlugIns フォルダの中に入れて
  ください。(ご自分で改造したスクリプトを上書きしないように注意してください)
    - Becky!のインストールディレクトリのPlugInsフォルダには、トラブル防止の
      ためにインストールしないでください。(特にデフォルトの
      C:\Program Files(x86)配下にインストールしているとき)

### ディレクトリ構成

```
\PlugIns … beckpy.dll本体が置かれる
    \beckpy … スクリプトファイル、README等が置かれる。runscript()で実行するときのディレクトリ
        \bkstartup … Becky!起動時に読み込まれてコールバックを受け取れるスクリプトが置かれる
```

* PlugIns\beckpy.dll … プラグインDLL本体
* PlugIns\beckpy\README.md … このファイル
* PlugIns\beckpy\Reference_API.md … BeckyAPI/Callbackリファレンス
* PlugIns\beckpy\Reference_Library.md … Beckyライブラリのリファレンス
* PlugIns\beckpy\beckpy.ini … beckpy INIファイル
* PlugIns\beckpy\Becky.py … BeckyAPIラッパーライブラリ(後述)
* PlugIns\beckpy\logger.py … ロガースクリプト
    - 使い方はサンプルスクリプトを参考にしてください
* PlugIns\beckpy\initbka.py … beckpy初期化時に必ず実行されるスクリプト
    - 基本的にはこのファイルは編集したり、beckpyから実行したりしないでください
* PlugIns\beckpy\openconsole.py … beckpyのCommandコンソールを開くときのスクリプト
    - 基本的にはこのファイルは編集したり、beckpyから実行したりしないでください
    - これを変更するとCommandコンソールウィンドウの動作をカスタマイズできます
* PlugIns\beckpy\openidleconsole.py … beckpyのIDLEコンソールを開くときのスクリプト
    - 基本的にはこのファイルは編集したり、beckpyから実行したりしないでください
    - これを変更するとIDLEコンソールウィンドウの動作をカスタマイズできます
* PlugIns\beckpy\beckpy_ical.py … サンプルスクリプト1
    - 現在選択したメールに text/calendar が含まれていたら、
      予定内容を本文の先頭にテンポラリで追記するスクリプト
* PlugIns\beckpy\beckpy_xmailer.py … サンプルスクリプト2
    - 選択中のメールのX-Mailerをメインウィンドウタイトルに
      表示するスクリプト
* PlugIns\beckpy\beckpy_count.py … サンプルスクリプト3
    - 現在のフォルダにあるメールから特定の単語が含まれる
      メールの件数を調べる
* PlugIns\beckpy\beckpy_count_gui.py … サンプルスクリプト4
    - 現在のフォルダにあるメールから特定の単語が含まれる
      メールの件数を調べるGUI版
* PlugIns\beckpy\beckpy_menusample.py … サンプルスクリプト5
    - OnMenuInit, RegisterCommand, RegisterUICallbackのサンプルスクリプト
* PlugIns\beckpy\bkstartup\beckpy_sample.py … コールバックサンプルスクリプト
    - Becky!からの全コールバックを受け取りログ出力するスクリプト
* PlugIns\beckpy\bkstartup\beckpy_gui.py … beckpy GUI設定画面スクリプト
    - beckpyのGUI設定画面

### Python 64bit 32bit の共存

コマンドプロンプトで py -0 とすると、インストール済みの Python を確認できます。

```
C:\>py -0
 -V:3.14-32       Python 3.14 (32-bit)
 -V:3.11 *        Python 3.11 (64-bit)
```

基本的にはバージョンが上位のものがデフォルトになりますが、

    * %LOCALAPPDATA%\py.ini
    * py.exe と同一フォルダの py.ini

で変更することも可能です。詳細はWeb検索してみてください。

```
[defaults]
python=3.11
```

また、pip を使う際にも注意が必要です。pip はシステム環境変数 PATH の
順番で最初に見つかったものが使われるので、beckpy用に 32bit Python
に対して明示的にライブラリをインストールするときは、

```
C:\>py -3.14-32 -m pip install hogehoge
```

というように py コマンドで 32bit版の Python仕様を強制し、pip
をモジュール指定して使うようにすると良いでしょう。


----------------------------------------------------------------------
## 使用法

* Becky! を起動したら、ツール→beckpy→「コンソールウィンドウを開く」を実行してください
    - Ctrl+P でも実行できます(beckpy.iniで変更可)
* するとコンソール画面が開きますので、そこで beckpy をインタラクティブに
  実行できます。
  ```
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
* 自作の Pythonスクリプトファイルは PlugIns\beckpy\myscript.py に置いて、
  runscript("myscript.py")で実行してください。
* サンプルとして beckpy_ical.py という、現在選択したメールに text/calendar が
  含まれていたら、予定内容を本文の先頭にテンポラリで追記するスクリプトが入っています。
  あらかじめ Windowsのコマンドプロンプトから pip install icalendar (前項pip注意点参照)で
  icalendar ライブラリをインストールしておいてください。そして、text/calendar
  が含まれるメール(e.g. Microsoft Teams からの会議案内メール)を開いて、
  コンソールウィンドウから runscript("beckpy_ical.py") を実行すれば動作確認できます。
    - また、PlugIns\beckpy\log に log_beckpy_ical.log というログファイルが
      できていると思います。添付の beckpy/logger.py の使い方も beckpy_ical.py
      から分かると思います。
* もう一つサンプルとして、Becky!からのコールバックを取得するスクリプトが
  あります。PlugIns\beckpy\bkstartup\beckpy_samply.py ですが、この bkstartup
  に置かれたスクリプトは Becky! 起動時に必ず実行されて、そこに特定の関数
  (BKC_Onhogehoge) が書かれていたら、それが Becky! からのコールバックとして
  実行されます。beckpy_sample.py はコールバックが呼ばれたことをログ
  (PlugIns\beckpy\log\log_bkstartup.beckpy_sample.log)に書き出すだけの処理を
  行っています。
    - 先述した beckpy_ical.py には BKC_OnOpenMail が含まれていますので、
      beckpy_ical.py を PlugIns\beckpy\bkstartup\ に移動して Becky! を再起動
      すると、text/calendar が含まれるメールを開いたときに自動的に実行される
      ようになります。
* beckpy GUI設定のbkstartupタブの「全てReload」を実行すると、
  PlugIns\beckpy\bkstartup\ に置いたスクリプトを再読み込みします
    - BKC_OnExitが実行されたあと、再読み込みしたBKC_OnStartが実行されます
    - ただし、Becky!自体を再起動しないと BKC_OnMenuInit(bka.BKC_MENU_MAIN,…)
      などは実行されません
* デバッグ用として bka.MessageBox(hwnd, message, caption, cmd) が使えます。
  Windows API の MessageBox を実行します。当然 MessageBox を閉じるまで
  スクリプトが止まるので注意してください。
* 別途、pip install prompt_toolkit pygments (前項pipの注意点も参照)
  として prompt_toolkit pygments を python にインストールしておくと、
  コンソール入力中のリアルタイムの色付けや、動的な入力補完が可能になります。
* BeckyAPIではありませんが、以下のようなbeckpy内部情報取得関数があります。
  詳細は[APIリファレンス](https://github.com/shinonon301/beckpy/wiki/API-Callback)を参照してください。
    - bka.startup - bkstartupファイル内のスクリプト読み込み状況を得る
    - bka.reloadstartup - bkstartupスクリプト再読み込み
    - bka.callback - bka.RegisterCommand()の登録状況を得る
    - bka.uicallback - bka.RegisterUICallback()の登録状況を得る


----------------------------------------------------------------------
## GUI設定画面

Becky!のツール→beckpy→beckpy GUI設定で開きます。
デフォルトではCtrl+Shift+Pでも開きます。

### スクリプトタブ

* PlugIns\beckpyフォルダに置かれているスクリプト一覧が表示されます。
* 選択すると下段にファイル先頭のコメント文が表示されます。
* 「実行」を押すと、選択中のスクリプトが実行されます。
* 「編集」を押すと、IDLE(Python製エディタ)でスクリプトが開きます。

### bkstartupタブ

* PlugIns\beckpy\bkstartupフォルダに置かれているコールバック対応スクリプト一覧が表示されます。
* 選択すると下段にファイル先頭のコメント文と、認識中のコールバック一覧が表示されます。
* 「Reload」を押すと、選択中のスクリプトがReloadされます。
* 「編集」を押すと、IDLE(Python製エディタ)でスクリプトが開きます。
* 「全てReload」を押すと、bkstartup中の全てのスクリプトがReloadされます。
    - beckpy_guiをReloadすると、Becky!メニューからの実行ができなくなる
      (BKC_OnMenuInit-bka.BKC_MENU_MAINはBecky!起動時にしか呼ばれないため)ので注意してください

### ログタブ

* PlugIns\beckpy\log中に置かれているログファイル一覧が表示されます。
* 「Tailを開く」ボタンを押すと、選択中のログファイルを追いかけるTailウィンドウが開きます。
    - 試しに log_bkstartup.beckpy_sample.log の Tailを開き、Becky!を色々操作してみてください
* 「フォルダを開く」ボタンを押すと、ログフォルダをexplorerで開きます。


### 設定タブ

* 「コンソールウィンドウを開く」「beckpy GUI設定を開く」のショートカットキーを変更できます。
* Keyは、Windowsの [Virtual-Keyコード](https://learn.microsoft.com/ja-jp/windows/win32/inputdev/virtual-key-codes)、または英字数字です。
* Shiftは、0x20だと +Ctrl、0x40だと +Shift、0x60だと +Ctrl+Shift、0xfeだと +Altになります。
* コンソール種類でCommand(WindowsのCommandプロンプト、デフォルト)かIDLE Shellから選択できます
    - Commandの方が反応が良いですが、基本的にBecky!自身のコンソール画面なので、
      Becky!のカレントウィンドウの変化(フォルダを移動した時)に追従したり、
      ×ボタンでウィンドウを閉じることができません(それをできるようにすると、Becky!ごと終了してしまう)
    - IDLEはPythonに標準で付属する学習向けの軽量な統合開発環境(IDE)で高機能で、
      helpコマンドでdocstringを閲覧できたりするのは良いですが、反応はイマイチです。
* 「設定更新」ボタンを押すと設定が変更されます。


----------------------------------------------------------------------
## 専用ライブラリ(Becky.py)説明

* BeckyAPI のラッパーライブラリです
* このライブラリは Becky! Ver.2.85.01 以上必須です
    - beckpyプラグイン自体はそれ以前のバージョンでも動作します
* PlugIns\beckpy\Reference_Library.md 参照


----------------------------------------------------------------------
## Becky! API説明

* Becky! Plug-In SDK を [Becky!のぺージ](https://www.rimarts.co.jp/becky-j.htm)
  からダウンロードして、その中にある PlugInSDK-j.txt を参照してください。
* 基本的に同じ関数名で bka. をつければ API を呼べます。
    - BKA_GetCurrentMail() → bka.GetCurrentMail()
* その他詳細は、PlugIns\beckpy\Reference_API.md 参照


----------------------------------------------------------------------
## Becky! Callback説明

* Callbackを受け取るにはスクリプトを PlugIns\beckpy\bkstartup に置いてください
* beckpy_sample.py を参考にしてください
* beckpy GUIからbkstartupタブの「Reload」「全てReload」で再読み込み可
* その他詳細は、PlugIns\beckpy\Reference_API.md 参照


----------------------------------------------------------------------
## ビルド方法

* Visual Studio 2022 Community をインストールしてください。
  詳細はググって調べてください。
* githubからソース一式を取得して、VS2022 の
  「x86 Native Tools Command Prompt for VS2022」を実行し、CMakeLists.txt
  があるフォルダに cd して以下のようにすればビルドできます。
  ```
  C:\VS2022\source> git clone https://github.com/shinonon301/beckpy
  C:\VS2022\source> cd beckpy
  C:\VS2022\source\beckpy> cmake -B build
  C:\VS2022\source\beckpy> cmake --build build --config Release --target makezip
    → C:\VS2022\source\beckpy\build\Release に beckpy-X.XX.XX.zip ができるので、
       それを解凍して Becky! のデータフォルダ(e.g. C:\Becky!\Yourname)の中の
       PlugIns フォルダの中に入れてください。（ご自身が作成・改造したスクリプトを
       誤って上書きしないように注意してください）
  ```
* インストールするには「cmake --install build」でもできますが、スクリプト
  ファイルも上書きされてしまう可能性があるので、気をつけてください。


----------------------------------------------------------------------
## 履歴

* Ver.0.00.01(2026/12/05)
    - 人柱初版
* Ver.0.01.00(2026/12/07)
    - Pythonスレッド整理他安定化
    - Becky便利ライブラリ(Becky.py、要Becky!2.85.01)添付
    - beckpy_icalをBecky.pyを使うバージョンも併記
* Ver.0.02.00(2026/12/08)
    - Startupスクリプトを再読み込みできるようにした
    - Startupスクリプトのコールバック関数呼び出しを効率化
    - ショートカットキー設定をiniファイルから読むようにした
    - Becky.py:jump()やnextunread()などいくつか機能追加
    - beckpy_ical.py:若干修正
    - beckpy_sample.py:若干修正
* Ver.0.03.00(2026/12/09)
    - スクリプトをCtrl+Cで停止したときにB2ごと終了する問題を修正
    - importlib.reloadではなく、runscript(スクリプトファイル名)を推奨するようにした
    - Becky.py:若干修正＆追加
    - beckpy_ical.py:若干修正
    - サンプルスクリプト追加(beckpy_xmailer.py,beckpy_count.py)
* Ver.0.03.01(2026/12/11)
    - NULLチェック強化
    - Becky:メールボックスIDを指定してBecky.Folderを生成したらBecky.Mailboxが返ってくるようにした
    - API/ライブラリドキュメント強化
* Ver.0.03.02(2026/12/14)
    - BeckyのUI言語が英語のときは英語でメニュー追加するようにした
    - Becky:言葉の使い方に問題があったのでいくつか非互換の変更を加えた(bk.mailbox→bk.mailboxes等)
    - Becky:その他サンプルライブラリ追加等微修正
* Ver.0.10.00(2026/12/16)
    - BeckyAPI RegisterCommandとRegisterUICallbackを実装
    - サンプルスクリプト(beckpy_menusample.py)も追加
    - ソースコードをmain/api/callbackに分割して整理
    - bkstartup中のスクリプト数をメモリが許す限り無限とした
    - APIの引数にデフォルト省略をいくつか追加(ドキュメント参照)
    - beckpy API startup()/reloadstartup()/callback()/uicallback()を追加
    - サンプルスクリプトの先頭に機能コメントを追加(伏線)
* Ver.0.10.01(2026/12/17)
    - Becky.py: Becky.Composeクラス追加
    - Becky.py: 必要な機能をすべて実装(のつもり)
    - Becky.py: ドキュメント更新
    - その他微修正
* Ver.0.99.00(2026/12/21)
    - Ver.1リリース候補版
    - beckpy GUI設定機能を追加。GUI機能はtkinterを使用しbeckpyで作られています
    - メニューの「Startupスクリプトを再読み込み」を廃止し、「beckpy GUI設定」に変更
    - Consoleを色付きにした(Pygments等を入れると入力補完などにも対応)
* Ver.1.00.00(2026/12/26)
    - Ver.1正式リリース版
    - コンソールをWindowsコンソールと、IDLEシェルの2通りから選択できるようにした
    - コンソールでのコード補完・Docstringの拡充
    - Beckyライブラリのメールステータスをenum.IntFlag型にした
    - その他若干修正
* Ver.1.00.01(2026/12/28)
    - Beckyライブラリのクラス定義ミス修正


----------------------------------------------------------------------
## 著作権

* このプラグインは使用者の自己責任において使用してください。
  作者はこのプラグインによって生じるいかなる損害も補償しません。
* このプラグインの著作権は私 しののん が保有しています。
* オリジナルアーカイブを改変しない限り、転載・再配布は自由です。
  フォークも自由に行っていただいて構いません。
  特に私まで確認の連絡をする必要はありません。

しののん  
https://github.com/shinonon301/beckpy  
https://github.com/shinonon301/beckpy/issues  

