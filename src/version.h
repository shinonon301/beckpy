// becky バージョン定義
//   cmakeで読み取るので最新バージョンは先に書くこと

// Startupスクリプトを再読み込みできるようにした
// Startupスクリプトのコールバック関数呼び出しを効率化
// ショートカットキー設定をiniファイルから読むようにした
// Becky.py:jump()やnextunread()などいくつか機能追加
// beckpy_ical.py:若干修正
// beckpy_sample.py:若干修正
#define BECKPY_VERSION "0.02.00"

#if 0
// Pythonスレッド整理他安定化
// Becky便利ライブラリ(Becky.py、要Becky!2.85.01)添付
// beckpy_icalをBecky.pyを使うバージョンも併記
#define BECKPY_VERSION "0.01.00"
// 人柱リリース
#define BECKPY_VERSION "0.00.01"
// 開発初版
#define BECKPY_VERSION "0.00.00"
#endif
