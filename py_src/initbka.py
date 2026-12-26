# DO NOT RUN AND EDIT IN BECKPY CONSOLE!!!!!
# beckpyでPythonモジュール bka 初期化時に呼ばれるスクリプト
# なので、beckpyのコンソールウィンドウや設定画面から実行しないでください
# 逆に詳しい人はこれを編集するとbkaの挙動を変更できます

import os, sys, re, bka
# Python32bit版のライブラリをimportできるようにpath追加
for path in sys.path:
    m = re.search(r"(^.+Python"+f"{sys.version_info.major}{sys.version_info.minor}"+r"\-32)", path)
    if m:
        for dirn in ["", r"\Lib", r"\DLLs", r"\Lib\site-packages", r"\Lib\site-packages\win32", r"\Lib\site-packages\win32\lib", r"\Lib\site-packages\Pythonwin"]:
            if f"{m.group(1)}{dirn}" not in sys.path and os.path.isdir(f"{m.group(1)}{dirn}"):
                sys.path.append(f"{m.group(1)}{dirn}")
        break
# メールディレクトリ\PlugIns\beckpyもpathに追加
dir = os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy')
if dir not in sys.path:
    sys.path.append(dir)
# メールディレクトリ\PlugIns\beckpyとbkstartupがなかったら作成
dir = os.path.join(dir, 'bkstartup')
os.makedirs(dir, exist_ok=True)
