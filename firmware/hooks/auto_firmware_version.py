from datetime import datetime, timezone
import os
import re

Import("env")

# Build in a parent repository without depending on git tags.
version = os.environ.get("UPSTATION_FW_VERSION", "0.3.0-upstation-dev")
if not re.fullmatch(r"[A-Za-z0-9._-]+", version):
    raise ValueError("Invalid firmware version")
date = datetime.now(timezone.utc).strftime("%Y%m%d")
env.Append(BUILD_FLAGS=[r'-D __FW_VERSION__=\"' + version + r'\"',
                        '-D __BUILD_DATE__=' + date])
