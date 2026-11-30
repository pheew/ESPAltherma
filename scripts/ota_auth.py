# PlatformIO post script: adds the OTA password to network (espota) uploads.
# The password is read from OTA_PASSWORD in src/secrets.h (gitignored), the same define the firmware uses
# in ArduinoOTA.setPassword(), so it never has to be written in platformio.ini.
# Serial (esptool) uploads are left alone: esptool does not know --auth.
import os
import re
import sys

Import("env")  # noqa: F821 (provided by PlatformIO)

# Letters, digits, - and _ only: " and \ break the C string, $ is SCons substitution, spaces and shell
# characters break the upload command.
SAFE = re.compile(r"^[A-Za-z0-9_-]+$")

secrets = os.path.join(env.subst("$PROJECT_SRC_DIR"), "secrets.h")  # noqa: F821
uploader = env.subst("$UPLOADER")  # noqa: F821

if uploader.endswith("espota.py") and os.path.isfile(secrets):
    with open(secrets, encoding="utf-8") as f:
        match = re.search(r'^\s*#define\s+OTA_PASSWORD\s+"([^"]*)"', f.read(), re.M)
    if match and match.group(1):
        password = match.group(1)
        if not SAFE.match(password):
            sys.stderr.write("Error: OTA_PASSWORD in src/secrets.h may only use letters, digits, - and _\n")
            env.Exit(1)  # noqa: F821
        # espota.py --debug logs all options, the password included: leave it out
        flags = [f for f in env["UPLOADERFLAGS"] if f != "--debug"]  # noqa: F821
        env.Replace(UPLOADERFLAGS=flags + ["--auth=" + password])  # noqa: F821
