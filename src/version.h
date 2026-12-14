// becky バージョン定義
//   cmakeで読み取るので最新バージョンは先に書くこと

// BeckyのUI言語が英語のときは英語でメニュー追加するようにした
// Becky:言葉の使い方に問題があったのでいくつか非互換の変更を加えた(bk.mailbox→bk.mailboxes等)
// Becky:その他サンプルライブラリ追加等微修正
#define BECKPY_VERSION "0.03.02"

#if 0
// NULLチェック強化
// Becky:メールボックスIDを指定してBecky.Folderを生成したらBecky.Mailboxが返ってくるようにした
// API/ライブラリドキュメント強化
#define BECKPY_VERSION "0.03.01"
// スクリプトをCtrl+Cで停止したときにB2ごと終了する問題を修正
// importlib.reloadではなく、runscript(スクリプトファイル名)を推奨するようにした
// Becky.py:若干修正＆追加
// beckpy_ical.py:若干修正
// サンプルスクリプト追加(beckpy_xmailer.py,beckpy_count.py)
#define BECKPY_VERSION "0.03.00"
// Startupスクリプトを再読み込みできるようにした
// Startupスクリプトのコールバック関数呼び出しを効率化
// ショートカットキー設定をiniファイルから読むようにした
// Becky.py:jump()やnextunread()などいくつか機能追加
// beckpy_ical.py:若干修正
// beckpy_sample.py:若干修正
#define BECKPY_VERSION "0.02.00"
// Pythonスレッド整理他安定化
// Becky便利ライブラリ(Becky.py、要Becky!2.85.01)添付
// beckpy_icalをBecky.pyを使うバージョンも併記
#define BECKPY_VERSION "0.01.00"
// 人柱リリース
#define BECKPY_VERSION "0.00.01"
// 開発初版
#define BECKPY_VERSION "0.00.00"
#endif
