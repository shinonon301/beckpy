# DO NOT RUN AND EDIT IN BECKPY CONSOLE!!!!!
# beckpyでコンソールウィンドウを開くときに実行されるスクリプト
# なので、beckpyのコンソールウィンドウや設定画面から実行しないでください
# 逆に詳しい人はこれを編集するとコンソールウィンドウの挙動を変更できます

import sys, code, re
_orig_in, _orig_out, _orig_err = sys.stdin, sys.stdout, sys.stderr
sys.stdin = open('CONIN$', 'r', encoding='utf-8')
sys.stdout = open('CONOUT$', 'w', encoding='utf-8')
sys.stderr = open('CONOUT$', 'w', encoding='utf-8')
richflag = True
try:
    import inspect
    import keyword
    import rlcompleter
    from prompt_toolkit import PromptSession
    from prompt_toolkit.key_binding import KeyBindings
    from prompt_toolkit.application import create_app_session
    from prompt_toolkit.formatted_text import ANSI
    from prompt_toolkit.completion import Completer, Completion, WordCompleter, merge_completers, PathCompleter
    from prompt_toolkit.document import Document
    from prompt_toolkit.shortcuts import CompleteStyle
    from prompt_toolkit.input import create_input
    from prompt_toolkit.output import create_output
    from prompt_toolkit.lexers import PygmentsLexer
    from pygments.lexers.python import PythonLexer
    kb = KeyBindings()
    @kb.add("c-z")
    def _(event):
        event.app.exit(exception=EOFError(),style="class:aborting")
    @kb.add("tab")
    def _(event):
        b = event.app.current_buffer
        if not b.document.current_line_before_cursor.strip():
            b.insert_text("    ")
        else:
            if b.complete_state:
                b.complete_next()
            else:
                b.start_completion(select_first=False)
except Exception as e:
    richflag = False
class RichInteractiveConsole(code.InteractiveConsole):
    CYAN='\033[36m'
    RED='\033[31m'
    YELLOW='\033[33m'
    GREEN='\033[32m'
    RESET='\033[0m'
    def __init__(self, locals=None, filename="<console>"):
        super().__init__(locals, filename)
        #import logger
        #self.log = logger.Logger("richconsole")
        try:
            self.richflag = richflag
            if self.richflag:
                class PythonNamespaceCompleter(Completer):
                    def __init__(self, parent, namespace: dict):
                        self.parent = parent
                        # 辞書をコピーせず参照を保持し、動的に追加される変数にも追従させる
                        self.locals = namespace
                        self.completer = rlcompleter.Completer(self.locals)
                    def get_completions(self, document, complete_event):
                        text = document.text_before_cursor
                        # 補完対象のトークン（識別子やドット区切りの属性アクセス）を抽出
                        word = ""
                        for ch in reversed(text):
                            if ch.isalnum() or ch in ("_", "."):
                                word = ch + word
                            else:
                                break
                        if not word:
                            return
                        state = 0
                        seen = set()
                        while True:
                            match = self.completer.complete(word, state)
                            if match is None:
                                break
                            state += 1
                            if match in seen:
                                continue
                            seen.add(match)
                            # 末尾の "()" または "(" を取り除く
                            lookup_name = match.removesuffix("()").removesuffix("(")
                            meta = self._get_meta(lookup_name)
                            yield Completion(
                                text=match,
                                start_position=-len(word),
                                display=match,
                                display_meta=meta,  # 空の場合は None を渡す
                            )
                    def _resolve_object(self, expr: str):
                        parts = expr.split(".")
                        if not parts:
                            return None
                        # 1. ルートオブジェクトの取得
                        if parts[0] in self.locals:
                            obj = self.locals[parts[0]]
                        else:
                            builtins_dict = self.locals.get("__builtins__", __builtins__)
                            if not isinstance(builtins_dict, dict):
                                builtins_dict = vars(builtins_dict)
                            if parts[0] not in builtins_dict:
                                return None
                            obj = builtins_dict[parts[0]]
                        if len(parts) == 1:
                            return obj
                        # 2. 途中の階層 (parts[1:-1])
                        for part in parts[1:-1]:
                            try:
                                obj = getattr(obj, part)
                            except Exception:
                                return None
                            if isinstance(obj, property) and obj.fget is not None:
                                ret_type = getattr(obj.fget, "__annotations__", {}).get("return")
                                if isinstance(ret_type, type):
                                    obj = ret_type
                                else:
                                    return None
                        # 3. 最後の要素 (parts[-1])
                        last_part = parts[-1]
                        try:
                            target = inspect.getattr_static(obj, last_part)
                        except AttributeError:
                            try:
                                return getattr(obj, last_part)
                            except Exception:
                                return None
                        # getattr_static で取れたものに __doc__ が無い場合、通常の getattr も試す（C拡張対策）
                        if not getattr(target, "__doc__", None) and not isinstance(target, property):
                            try:
                                bound_target = getattr(obj, last_part)
                                if getattr(bound_target, "__doc__", None):
                                    return bound_target
                            except Exception:
                                pass
                        return target
                    def _get_meta(self, expr: str):
                        obj = self._resolve_object(expr)
                        if obj is None:
                            return None
                        # ラッパーオブジェクト（property, classmethod, staticmethod）のアンラップ
                        if isinstance(obj, property):
                            target = obj.fget
                        elif isinstance(obj, (classmethod, staticmethod)):
                            target = obj.__func__
                        else:
                            target = obj
                        if target is None:
                            return None
                        try:
                            doc = inspect.getdoc(target)
                        except Exception:
                            doc = None
                        # 継承元の親クラスから docstring を探すフォールバック
                        if not doc and "." in expr:
                            parent_expr, attr_name = expr.rsplit(".", 1)
                            parent_obj = self._resolve_object(parent_expr)
                            if parent_obj is not None:
                                cls = parent_obj if isinstance(parent_obj, type) else type(parent_obj)
                                for base in cls.__mro__[1:]:
                                    base_attr = base.__dict__.get(attr_name)
                                    if base_attr is not None:
                                        if isinstance(base_attr, property):
                                            base_attr = base_attr.fget
                                        elif isinstance(base_attr, (classmethod, staticmethod)):
                                            base_attr = base_attr.__func__
                                        doc = inspect.getdoc(base_attr)
                                        if doc:
                                            break
                        if not doc:
                            return None
                        # 変数やインスタンス自身に「int」や「str」などの汎用型の docstring が出るのを防ぐ
                        if not isinstance(target, type) and not callable(target) and not isinstance(obj, property):
                            if doc == inspect.getdoc(type(target)):
                                return None
                        first_line = doc.strip().splitlines()[0]
                        return first_line[:80]
                class StringPathCompleter(Completer):
                    def __init__(self, parent, expanduser=True):
                        self.parent = parent
                        self.path_completer = PathCompleter(expanduser=expanduser)
                        self.quote_pattern = re.compile(r"""(['"])((?:\\.|(?!\1).)*)$""")
                    def get_completions(self, document, complete_event):
                        text_before_cursor = document.text_before_cursor
                        match = self.quote_pattern.search(text_before_cursor)
                        if not match:
                            return
                        quote_char = match.group(1)
                        inner_text = match.group(2)
                        prefix = text_before_cursor[: match.start()]
                        is_raw = prefix.endswith(("r", "R", "fr", "rf", "FR", "RF"))
                        if not is_raw:
                            inner_text_for_path = inner_text.replace("\\\\", "\\")
                        else:
                            inner_text_for_path = inner_text
                        sub_doc = Document(
                            text=inner_text_for_path,
                            cursor_position=len(inner_text_for_path)
                        )
                        for completion in self.path_completer.get_completions(sub_doc, complete_event):
                            yield completion
                pt_input = create_input(stdin=sys.stdin)
                pt_output = create_output(stdout=sys.stdout)
                beckpy_words = ["Becky", "MailStatus"]
                beckpy_word_completer = WordCompleter(beckpy_words)
                py_completer = PythonNamespaceCompleter(self, self.locals)
                path_completer = StringPathCompleter(self)
                combined_completer = merge_completers([beckpy_word_completer, py_completer, path_completer])
                with create_app_session(input=pt_input, output=pt_output):
                    self.session = PromptSession(
                        lexer=PygmentsLexer(PythonLexer), # 色付け
                        key_bindings=kb, # Ctrl+ZとTABキーの動作
                        mouse_support=False, # マウスホイールを有効に
                        completer=combined_completer, # キーワードや関数クラス名やファイル名補完
                        complete_style=CompleteStyle.COLUMN,
                        reserve_space_for_menu=5 # 補完候補用に5行あける
                    )
            else:
                sys.ps1 = f"{self.CYAN}>>> {self.RESET}"
                sys.ps2 = f"{self.YELLOW}... {self.RESET}"
        except Exception as e:
            bka.MessageBox(0,str(e),"",0)
            self.richflag = False
            self.session = None
            sys.ps1 = f"{self.CYAN}>>> {self.RESET}"
            sys.ps2 = f"{self.YELLOW}... {self.RESET}"
    def write(self, data):
        sys.stderr.write(f"{self.RED}{data}{self.RESET}")
        sys.stderr.flush()
    def raw_input(self, prompt=''):
        if self.richflag and self.session:
            colored_prompt = ANSI(f"{self.CYAN}{prompt}{self.RESET}")
            return self.session.prompt(colored_prompt)
        else:
            colored_prompt = f"{self.CYAN}{prompt}{self.RESET}"
            return input(colored_prompt)
try:
    con = RichInteractiveConsole()
    con.push("import os, bka, sys, runpy")
    #con.push("os.chdir(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy'))")
    # ↑カレントディレクトリを移動しても、Becky!でフォルダ移動するとそこにカレントディレクトリが移ってしまう
    con.push("os.environ['USERPROFILE'] = os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy')")
    con.push("os.chdir(os.environ['USERPROFILE'])")
    # ↑なので、ホームディレクトリをコンソール内だけはbeckpyのディレクトリにするようにした
    con.push("def runscript(fn: str):\n  if os.path.isfile(fn):\n    _ = runpy.run_path(fn, run_name='__console__')\n  else:\n    _ = runpy.run_path(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy', fn), run_name='__console__')\n")
    banner = f"{RichInteractiveConsole.GREEN}Becky! Internet Mail Version {bka.GetVersion()}\nPython {sys.version}\nWelcome to beckpy ver.{bka.PLUGIN_VERSION} console. Type exit() or Ctrl-Z to close.{RichInteractiveConsole.RESET}"
    con.interact(banner=banner)
except SystemExit:
    pass
except Exception as e:
    bka.MessageBox(0, str(e), "beckpy", 0);
finally:
    sys.stdin.close()
    sys.stdout.close()
    sys.stderr.close()
    sys.stdin, sys.stdout, sys.stderr = _orig_in, _orig_out, _orig_err
