#!/usr/bin/python3
# -*- coding: utf-8 -*-
# beckpy logger ライブラリ
# 使い方は他のスクリプト参照
# logファイルは PlugIns/beckpy/log フォルダに書き出されます
#   2026/12 shinonon


from logging import Formatter, handlers, StreamHandler, getLogger, DEBUG, INFO, WARN
import inspect
import sys
import os
import shutil
import datetime

class Logger:
    def __init__(self, name=None, conf=None):
        if name is None:
            frame = inspect.currentframe()
            try:
                caller = frame.f_back if frame else None
                if caller is None:
                    name = "none"
                else:
                    name = caller.f_globals.get("__name__", "")
            finally:
                del frame
        self.logger = getLogger(name)
        self.logger.setLevel(DEBUG)
        formatter = Formatter("[%(asctime)s][%(process)d][%(name)s][%(levelname)s]%(message)s")

        # file
        outputdir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "log")
        maxBytes = 1000000
        backupCount = 3
        level = DEBUG
        self.handlerst = None
        if conf:
            try:
                if "stdout" in conf:
                    if conf["stdout"]:
                        # stdout
                        self.handlerst = StreamHandler()
                        self.handlerst.setLevel(INFO)
                        self.handlerst.setFormatter(formatter)
                        self.logger.addHandler(self.handlerst)
                if "dir" in conf:
                    outputdir = str(conf["dir"])
                    if outputdir[0:1] != os.sep:
                        outputdir = os.path.join(os.path.dirname(sys.argv[0]), outputdir)
                if "level" in conf:
                    level = int(eval(conf["level"]))
                if "count" in conf:
                    backupCount = int(conf["count"])
                if "size" in conf:
                    maxBytes = int(conf["size"])
            except:
                pass
        try:
            if not os.path.isdir(outputdir):
                os.makedirs(outputdir)
        except:
            pass
        self.outputdir = outputdir
        self.filename = os.path.join(outputdir, 'log_{}.log'.format(name))
        self.handlerf = handlers.RotatingFileHandler(
            filename = self.filename,
            maxBytes = maxBytes,
            backupCount = backupCount,
            encoding="utf-8"
        )
        self.handlerf.setLevel(level)
        self.handlerf.setFormatter(formatter)
        self.logger.addHandler(self.handlerf)
        self.info("logger setup: {} {} {} {}".format(os.path.join(outputdir, 'log_{}.log'.format(name)), maxBytes, backupCount, level))

    def close(self):
        for h in self.logger.handlers[:]:
            h.close()
            self.logger.removeHandler(h)

    def getoutdir(self):
        return(self.outputdir)

    def location(self):
        frame = inspect.currentframe().f_back.f_back
        return("[{}:{}]".format(frame.f_code.co_name, frame.f_lineno))

    def verbose(self, *msg):
        try:
            self.logger.log(DEBUG-1, f"{self.location()} {' '.join(map(str, msg))}")
        except:
            pass

    def debug(self, *msg):
        try:
            self.logger.debug(f"{self.location()} {' '.join(map(str, msg))}")
        except:
            pass

    def info(self, *msg):
        try:
            self.logger.info(f"{self.location()} {' '.join(map(str, msg))}")
        except:
            pass

    def warn(self, *msg):
        try:
            self.logger.warning(f"{self.location()} {' '.join(map(str, msg))}")
        except:
            pass

    def error(self, *msg):
        try:
            self.logger.error(f"{self.location()} {' '.join(map(str, msg))}")
        except:
            pass

    def critical(self, *msg):
        try:
            self.logger.critical(f"{self.location()} {' '.join(map(str, msg))}")
        except:
            pass
    
    def freeze(self):
        try:
            self.handlerf.flush()
            shutil.copy(self.filename, self.filename + ".{}".format(datetime.datetime.now().strftime("%Y%m%d_%H%M%S")))
        except:
            pass
