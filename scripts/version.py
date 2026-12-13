# PlatformIO pre-script: injects version/revision defines.
# Version comes from env ISPINDHUB_VERSION (set by the release workflow from the git tag),
# otherwise falls back to a dev build. Values are bare tokens (src/web.h stringifies them).
import os
Import("env")

version = os.environ.get("ISPINDHUB_VERSION", "0.0.0")
rev = os.environ.get("ISPINDHUB_REV", "Dev")
env.Append(CPPDEFINES=[("PIO_SRC_TAG", version), ("PIO_SRC_REV", rev)])
