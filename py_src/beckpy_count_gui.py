# メール集計サンプルスクリプトGUI版
# 現在のフォルダーから特定の単語が含まれる
# メールの件数を返し、メールを一覧から選択して
# ジャンプできるようにするスクリプト
#   2026/12 shinonon

import bka
if bka.GetVersion() >= "2.85.01":
    from Becky import Becky
    import tkinter as tk
    from tkinter import ttk
    from tkinter import simpledialog
    import logger
    log = logger.Logger()
    bk = Becky()
    if bk.uijp:
        searchstr = simpledialog.askstring("入力", "検索文字列を入力してください", initialvalue="よろしく")
    else:
        searchstr = simpledialog.askstring("Input", "Search String", initialvalue="Hello")
    if searchstr:
        try:
            root = tk.Tk()
            root.title(__name__)
            root.geometry("500x300")
            label = tk.Label(root)
            listbox = tk.Listbox(root)
            mails = []
            for mail in bk.curfolder.mails:  # 現在のフォルダーの全メールを検索
                plain_part = mail.email.get_body(preferencelist=("plain",)) # メールのPlainPartを得る
                if plain_part:
                    if searchstr in plain_part.get_content():  # PlainPartにsearchstrが含まれていれば
                        mails.append(mail)  # mailsに足していく
                        listbox.insert(tk.END, f"{mail.sdate} {mail.subject}") # listboxにも足していく
            if bk.uijp:
                log.debug(f"総数 {len(mails)}件")
                label["text"] = f"総数 {len(mails)}件"
            else:
                log.debug(f"Total {len(mails)} mails")
                label["text"] = f"Total {len(mails)} mails"
            label.pack(side="top", anchor="center", pady=5) # labelをウィンドウtopに配置
            listbox.pack(fill=tk.BOTH, expand=True) # listboxをその下に領域いっぱいに配置
            def listbox_selected(event):
                bk.jump(mails[listbox.curselection()[0]])   # 選択されたメールにジャンプ
                bka.SelectText(searchstr, 0, 0) # 検索文字列にフォーカス
            listbox.bind('<<ListboxSelect>>', listbox_selected) # クリックイベントを登録
            root.mainloop()
        except Exception as e:
            log.error(e)
            root.destroy()
        finally:
            log.close()
            del root
else:
    raise ImportError("このスクリプトは Becky! Ver.2.85.01 以上が必要です")
