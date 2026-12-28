// becky バージョン定義
//   cmakeで読み取るので最新バージョンは先に書くこと

// 2026/12/28
// Beckyライブラリのクラス定義ミス修正
#define BECKPY_VERSION "1.00.01"

#if 0
// 2026/12/26: Ver.1正式リリース版
// コンソールをWindowsコンソールと、IDLEシェルの2通りから選択できるようにした
// コンソールでのコード補完・Docstringの拡充
// Beckyライブラリのメールステータスをenum.IntFlag型にした
// その他若干修正
#define BECKPY_VERSION "1.00.00"
// 2026/12/21
// Ver.1リリース候補版
// beckpy GUI設定機能を追加。GUI機能はtkinterを使用しbeckpyを使って作られています
// メニューの「Startupスクリプトを再読み込み」を廃止し、「beckpy GUI設定」に変更
// Consoleを色付きにした(Pygments等を入れると入力補完などにも対応)
#define BECKPY_VERSION "0.99.00"
// 2026/12/17
// Becky.py: Becky.Composeクラス追加
// Becky.py: 必要な機能をすべて実装(のつもり)
// Becky.py: ドキュメント更新
// その他微修正
#define BECKPY_VERSION "0.10.01"
// 2026/12/16
// BeckyAPI RegisterCommandとRegisterUICallbackを実装
// サンプルスクリプト(beckpy_menusample.py)も追加
// ソースコードをmain/api/callbackに分割して整理
// bkstartup中のスクリプト数をメモリが許す限り無限とした
// APIの引数にデフォルト省略をいくつか追加(ドキュメント参照)
// beckpy API startup()/reloadstartup()/callback()/uicallback()を追加
// サンプルスクリプトの先頭に機能コメントを追加(伏線)
#define BECKPY_VERSION "0.10.00"
// 2026/12/14
// BeckyのUI言語が英語のときは英語でメニュー追加するようにした
// Becky:言葉の使い方に問題があったのでいくつか非互換の変更を加えた(bk.mailbox→bk.mailboxes等)
// Becky:その他サンプルライブラリ追加等微修正
#define BECKPY_VERSION "0.03.02"
// 2026/12/11
// NULLチェック強化
// Becky:メールボックスIDを指定してBecky.Folderを生成したらBecky.Mailboxが返ってくるようにした
// API/ライブラリドキュメント強化
#define BECKPY_VERSION "0.03.01"
// 2026/12/09
// スクリプトをCtrl+Cで停止したときにB2ごと終了する問題を修正
// importlib.reloadではなく、runscript(スクリプトファイル名)を推奨するようにした
// Becky.py:若干修正＆追加
// beckpy_ical.py:若干修正
// サンプルスクリプト追加(beckpy_xmailer.py,beckpy_count.py)
#define BECKPY_VERSION "0.03.00"
// 2026/12/08
// Startupスクリプトを再読み込みできるようにした
// Startupスクリプトのコールバック関数呼び出しを効率化
// ショートカットキー設定をiniファイルから読むようにした
// Becky.py:jump()やnextunread()などいくつか機能追加
// beckpy_ical.py:若干修正
// beckpy_sample.py:若干修正
#define BECKPY_VERSION "0.02.00"
// 2026/12/07
// Pythonスレッド整理他安定化
// Becky便利ライブラリ(Becky.py、要Becky!2.85.01)添付
// beckpy_icalをBecky.pyを使うバージョンも併記
#define BECKPY_VERSION "0.01.00"
// 2026/12/05 人柱リリース
#define BECKPY_VERSION "0.00.01"
// 開発初版
#define BECKPY_VERSION "0.00.00"
#endif
