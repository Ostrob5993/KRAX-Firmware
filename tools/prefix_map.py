# Strip local user paths from firmware strings (__FILE__, assert/log paths).
import os

Import("env")  # noqa: F821 (PlatformIO SCons environment)

home = os.path.expanduser("~").replace("\\", "/").rstrip("/")
if home:
    env.Append(BUILD_FLAGS=[
        f"-ffile-prefix-map={home}=.",
        f"-fmacro-prefix-map={home}=.",
    ])
