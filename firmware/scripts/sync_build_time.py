Import("env")

import datetime
import os
import time


source_date_epoch = os.environ.get("SOURCE_DATE_EPOCH")
build_epoch_utc = (
    int(source_date_epoch) if source_date_epoch is not None else int(time.time())
)

timezone_override = os.environ.get("XIAOMIAO_BUILD_TZ_MINUTES")
if timezone_override is not None:
    timezone_minutes = int(timezone_override)
else:
    local_now = datetime.datetime.now().astimezone()
    utc_offset = local_now.utcoffset()
    timezone_minutes = (
        0 if utc_offset is None else int(utc_offset.total_seconds() // 60)
    )

env.Append(
    CPPDEFINES=[
        ("XIAOMIAO_BUILD_EPOCH_UTC", build_epoch_utc),
        ("XIAOMIAO_BUILD_TZ_MINUTES", timezone_minutes),
    ]
)

print(
    "[BUILD-TIME] epoch={} timezone={:+d}min reproducible={}".format(
        build_epoch_utc,
        timezone_minutes,
        source_date_epoch is not None,
    )
)
