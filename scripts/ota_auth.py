# PlatformIO post script: adds the OTA password to network (espota) uploads.
# The password is read from OTA_PASSWORD in src/secrets.h (gitignored), the same define the firmware uses
# in ArduinoOTA.setPassword(), so it never has to be written in platformio.ini.
# Serial (esptool) uploads are left alone: esptool does not know --auth.
import os
import re

Import("env")  # noqa: F821 (provided by PlatformIO)

secrets = os.path.join(env.subst("$PROJECT_SRC_DIR"), "secrets.h")  # noqa: F821
uploader = env.subst("$UPLOADER")  # noqa: F821

if uploader.endswith("espota.py") and os.path.isfile(secrets):
    with open(secrets, encoding="utf-8") as f:
        match = re.search(r'^\s*#define\s+OTA_PASSWORD\s+"([^"]*)"', f.read(), re.M)
    if match and match.group(1):
        env.Append(UPLOADERFLAGS=["--auth=" + match.group(1)])  # noqa: F821
