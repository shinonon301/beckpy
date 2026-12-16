# メール集計サンプルスクリプト
# 現在のフォルダーから特定の単語が含まれる
# メールの件数を返すスクリプト
#   2026/12 shinonon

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
