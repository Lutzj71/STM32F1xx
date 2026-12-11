# PlatformIO pre-build script: compiles Src/driver.c with FW_BUILD_STAMP = build time, shown by $I as
# [DRIVER OPTIONS:BUILD=...]. Lets the touch panel check that a firmware update over the SD card took effect.
# Only driver.c gets the define, so a build recompiles just that file.
import datetime
import os
Import("env")

stamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")


def add_stamp(env, node):
    if os.path.normcase(node.get_path()).endswith(os.path.normcase(os.path.join("Src", "driver.c"))):
        return env.Object(node, CPPDEFINES=list(env["CPPDEFINES"]) + [("FW_BUILD_STAMP", env.StringifyMacro(stamp))])
    return node


env.AddBuildMiddleware(add_stamp)
