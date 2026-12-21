# DO NOT EDIT AND RUN IN BECKPY CONSOLE!!!!!
# beckpyでコンソールウィンドウを開くときに実行されるスクリプト
# なので、beckpyのコンソールウィンドウや設定画面から実行しないでください

import sys, code
_orig_in, _orig_out, _orig_err = sys.stdin, sys.stdout, sys.stderr
sys.stdin = open('CONIN$', 'r', encoding='utf-8')
sys.stdout = open('CONOUT$', 'w', encoding='utf-8')
sys.stderr = open('CONOUT$', 'w', encoding='utf-8')
pygflag = True
try:
    import rlcompleter
    from prompt_toolkit import PromptSession
    from prompt_toolkit.key_binding import KeyBindings
    from prompt_toolkit.application import create_app_session
    from prompt_toolkit.formatted_text import ANSI
    from prompt_toolkit.completion import Completer, Completion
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
    pygflag = False
class RichInteractiveConsole(code.InteractiveConsole):
    CYAN='\033[36m'
    RED='\033[31m'
    YELLOW='\033[33m'
    GREEN='\033[32m'
    RESET='\033[0m'
    def __init__(self, locals=None, filename="<console>"):
        super().__init__(locals, filename)
        try:
            self.pygflag = pygflag
            if self.pygflag:
                class PythonNamespaceCompleter(Completer):
                    def __init__(self, namespace: dict):
                        self.rl_completer = rlcompleter.Completer(namespace)
                    def get_completions(self, document, complete_event):
                        word = document.get_word_before_cursor(WORD=True)
                        for sep in (" ", "(", "[", "{", ",", ":", "=", "+", "-", "*", "/"):
                            if sep in word:
                                word = word.rsplit(sep, 1)[-1]
                        if not word:
                            return
                        state = 0
                        seen = set()
                        while True:
                            match = self.rl_completer.complete(word, state)
                            if match is None:
                                break
                            state += 1
                            if match not in seen:
                                seen.add(match)
                                yield Completion(match, start_position=-len(word))
                pt_input = create_input(stdin=sys.stdin)
                pt_output = create_output(stdout=sys.stdout)
                with create_app_session(input=pt_input, output=pt_output):
                    self.session = PromptSession(lexer=PygmentsLexer(PythonLexer), key_bindings=kb, mouse_support=False, completer=PythonNamespaceCompleter(self.locals))
            else:
                sys.ps1 = f"{self.CYAN}>>> {self.RESET}"
                sys.ps2 = f"{self.YELLOW}... {self.RESET}"
        except Exception as e:
            self.pygflag = False
            self.session = None
            sys.ps1 = f"{self.CYAN}>>> {self.RESET}"
            sys.ps2 = f"{self.YELLOW}... {self.RESET}"
    def write(self, data):
        sys.stderr.write(f"{self.RED}{data}{self.RESET}")
        sys.stderr.flush()
    def raw_input(self, prompt=''):
        if pygflag and self.session:
            colored_prompt = ANSI(f"{self.CYAN}{prompt}{self.RESET}")
            return self.session.prompt(colored_prompt)
        else:
            colored_prompt = f"{self.CYAN}{prompt}{self.RESET}"
            return input(colored_prompt)
try:
    con = RichInteractiveConsole()
    con.push("import os, bka, sys, runpy")
    con.push("os.chdir(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy'))")
    con.push("def runscript(scriptfile: str):\n  _ = runpy.run_path(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy', os.path.basename(scriptfile)), run_name='__console__')\n")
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
