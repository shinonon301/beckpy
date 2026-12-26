# DO NOT RUN AND EDIT IN BECKPY CONSOLE!!!!!
# beckpyでコンソールウィンドウをIDLEで開くときに実行されるスクリプト
# なので、beckpyのコンソールウィンドウや設定画面から実行しないでください
# 使用するには、ファイル名を openidleconsole.py にしてください
# そうでない場合は openconsole.py が使われて Windows Console が開きます

import sys
_KEEP_GLOBALS = {
    "__name__", "__doc__", "__package__", "__loader__", "__spec__", "__builtins__",
    "bka", "_clear_main_namespace", "_KEEP_GLOBALS",
    "_orig_begin", "custom_begin",
    "CUSTOM_WORDS", "_orig_fetch_completions", "custom_fetch_completions",
    "_BUILTIN_DOCS", "_get_short_doc", "_orig_show_window", "_custom_show_window",
}
def _clear_main_namespace():
    main_mod = sys.modules.get("__main__")
    if main_mod is not None:
        for key in list(main_mod.__dict__.keys()):
            if key not in _KEEP_GLOBALS:
                del main_mod.__dict__[key]
_clear_main_namespace()
import sys, os, io, runpy, inspect, builtins
import tkinter as tk
from idlelib import pyshell, autocomplete, autocomplete_w
# GUIアプリで stdout/stderr が None の場合のエラー防止
if sys.stdout is None:
    sys.stdout = io.StringIO()
if sys.stderr is None:
    sys.stderr = io.StringIO()
if not hasattr(sys, 'argv') or not sys.argv:
    sys.argv = ['idle']
# 1. PyShell.begin のカスタムパッチ（初回のみ適用）
if not getattr(pyshell.PyShell.begin, '_is_custom', False):
    _orig_begin = pyshell.PyShell.begin
    def custom_begin(self):
        orig_write = self.write
        self.write = lambda s, tags=(): None
        try:
            res = _orig_begin(self)
        finally:
            self.write = orig_write
        if res:
            self.text.configure(state='normal')
            self.text.delete('1.0', 'end')
            self.text.mark_set('iomark', '1.0')
            self.write(f'Becky! Internet Mail Version {bka.GetVersion()}\n')
            self.write(f'Python {sys.version}\n')
            self.write(f'Welcome to beckpy ver.{bka.PLUGIN_VERSION} IDLE shell.\n')
            keys = self.text.event_info('<<close-all-windows>>')
            if isinstance(keys, tuple):
                self.write(f"Type {keys[0]} to close. Type help() for more information.\n")
            else:
                self.write(f"Type exit() to close. Type help() for more information.\n")
            self.showprompt()
        return res
    custom_begin._is_custom = True
    pyshell.PyShell.begin = custom_begin
# 2. AutoComplete のカスタムパッチ（初回のみ適用）
CUSTOM_WORDS = ["Becky"]
if not getattr(autocomplete.AutoComplete, "_custom_patched", False):
    _orig_fetch_completions = autocomplete.AutoComplete.fetch_completions
    def custom_fetch_completions(self, what, mode):
        smalll, bigl = _orig_fetch_completions(self, what, mode)
        if mode == autocomplete.ATTRS and what == "":
            merged_big = sorted(set(bigl) | set(CUSTOM_WORDS))
            merged_small = sorted(merged_big, key=lambda s: s.lower())
            return merged_small, merged_big
        return smalll, bigl
    autocomplete.AutoComplete._custom_patched = True
    autocomplete.AutoComplete.fetch_completions = custom_fetch_completions
if not getattr(autocomplete_w.AutoCompleteWindow, "_custom_patched", False):
    _BUILTIN_DOCS = {
        getattr(builtins, name).__doc__
        for name in dir(builtins)
        if getattr(getattr(builtins, name), "__doc__", None)
    }
    _BUILTIN_DOCS.add(object.__doc__)
    def _get_short_doc(namespace, base_expr, attr_name):
        try:
            def _resolve_root(name):
                if name in namespace:
                    return namespace[name]
                if hasattr(builtins, name):
                    return getattr(builtins, name)
                if name in sys.modules:
                    return sys.modules[name]
                return None
            if base_expr:
                parts = base_expr.split(".")
                obj = _resolve_root(parts[0])
                for p in parts[1:]:
                    if obj is None:
                        break
                    obj = inspect.getattr_static(obj, p, None)
                if obj is None:
                    return ""
                target = inspect.getattr_static(obj, attr_name, None)
            else:
                target = _resolve_root(attr_name)
            if target is None:
                return ""
            if isinstance(target, property) and target.fget:
                doc = inspect.getdoc(target.fget)
            else:
                doc = inspect.getdoc(target)
            if not doc or doc in _BUILTIN_DOCS:
                return ""
            first_line = doc.splitlines()[0].strip()
            return first_line[:60] + ("..." if len(first_line) > 60 else "")
        except Exception:
            return ""
    _orig_show_window = autocomplete_w.AutoCompleteWindow.show_window
    def _custom_show_window(self, comp_lists, index, complete, mode, userWantsWin):
        _orig_show_window(self, comp_lists, index, complete, mode, userWantsWin)
        if not getattr(self, "listbox", None):
            return
        try:
            widget = self.widget
            insert_idx = widget.index("insert")
            line_start = widget.index(f"{insert_idx} linestart")
            line_text = widget.get(line_start, insert_idx)
            base_expr = ""
            if "." in line_text:
                before_dot = line_text.rsplit(".", 1)[0]
                for sep in (" ", "(", "[", "{", "=", ",", ":", "\t"):
                    if sep in before_dot:
                        before_dot = before_dot.rsplit(sep, 1)[-1]
                base_expr = before_dot.strip()
            namespace = {}
            if hasattr(widget, "interp") and hasattr(widget.interp, "locals"):
                namespace = widget.interp.locals
            self.listbox.config(font="TkFixedFont")
            self.listbox.delete(0, tk.END)
            max_len = max((len(c) for c in self.completions), default=10)
            for comp in self.completions:
                doc = _get_short_doc(namespace, base_expr, comp)
                if doc:
                    display_text = f"{comp:<{max_len}}  | {doc}"
                else:
                    display_text = comp
                self.listbox.insert(tk.END, display_text)
            if any("|" in self.listbox.get(i) for i in range(self.listbox.size())):
                self.listbox.config(width=65)
            self.listbox.selection_set(0)
            self.listbox.activate(0)
        except Exception:
            pass
    autocomplete_w.AutoCompleteWindow._custom_patched = True
    autocomplete_w.AutoCompleteWindow.show_window = _custom_show_window
root = None
flist = None
shell = None
text = None
close_state = {"done": False}
def _cleanup_all():
    if close_state["done"]:
        return
    close_state["done"] = True
    if text is not None:
        try:
            for after_id in text.tk.call("after", "info"):
                text.after_cancel(after_id)
        except tk.TclError:
            pass
    if shell is not None and getattr(shell, "interp", None) and getattr(shell.interp, "locals", None):
        shell.interp.locals.clear()
    if flist is not None:
        flist.pyshell = None
        flist.inversedict.clear()
        flist.dict.clear()
    pyshell.flist = None
    pyshell.root = None
    if root is not None:
        try:
            root.quit()
            root.destroy()
        except tk.TclError:
            pass
try:
    def runscript(fn: str) -> None:
        if os.path.isfile(fn):
            _ = runpy.run_path(fn, run_name='__console__')
        else:
            _ = runpy.run_path(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy', fn), run_name='__console__')
    pyshell.root = None
    pyshell.flist = None
    root = tk.Tk(className='Idle')
    root.withdraw()
    pyshell.root = root
    pyshell.PyShell.shell_title = f"beckpy ver.{bka.PLUGIN_VERSION}"
    flist = pyshell.PyShellFileList(root)
    pyshell.flist = flist
    shell = flist.open_shell()
    os.chdir(os.path.join(bka.GetDataFolder(), 'PlugIns', 'beckpy'))
    if shell:
        shell.interp.locals["runscript"] = runscript
        # 必要に応じてホストアプリのローカル変数やモジュールを注入
        #shell.interp.locals.update(globals())
        if isinstance(shell.interp.locals.get('dir'), str):
            del shell.interp.locals['dir']
        text = shell.text
        def preserve_insert(event):
            saved_pos = text.index("insert")
            text.after_idle(lambda: text.mark_set("insert", saved_pos))
        for ev in (
            "<Button-1>",
            "<B1-Motion>",
            "<Double-Button-1>",
            "<Triple-Button-1>",
            "<ButtonRelease-1>",
        ):
            text.bind(ev, preserve_insert, add="+")
        # 選択したまま文字を打ち始めた際、選択範囲を削除せず解除してから入力する
        def clear_sel_on_type(event):
            if event.char and event.char.isprintable():
                text.tag_remove("sel", "1.0", "end")
        text.bind("<Key>", clear_sel_on_type, add="+")
        orig_close = shell.close
        def on_shell_close(*args):
            if close_state["done"]:
                return "break"
            res = None
            try:
                res = orig_close()
            finally:
                _cleanup_all()
            return res
        shell.close = on_shell_close
        if getattr(shell, "top", None):
            shell.top.protocol("WM_DELETE_WINDOW", on_shell_close)
        root.mainloop()
except SystemExit:
    pass
finally:
    # Shellを閉じるときにShellで作ったObjectはすべて忘れる
    try:
        _cleanup_all()
    except:
        pass
    try:
        _clear_main_namespace()
    except:
        pass
    import gc
    gc.collect()

