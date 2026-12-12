import Becky
import tkinter.simpledialog
bk = Becky.Becky()
searchstr = tkinter.simpledialog.askstring("入力", "検索文字列を入力してください", initialvalue="よろしく")
cnt = 0
for mail in bk.curfolder.mail:  # 現在のフォルダーの全メールを検索
    plain_part = mail.email.get_body(preferencelist=("plain",)) # メールのPlainPartを得る
    if plain_part:
        if searchstr in plain_part.get_content():  # PlainPartにsearchstrが含まれていれば
            print(mail.sdate, mail.subject) # 送信日時と件名を表示し
            cnt += 1 # カウンタをプラス
print(f"総数 {cnt}件") # 最後に総件数を表示
