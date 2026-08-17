import time

Import("env")

env.Append(
    CPPDEFINES=[
        ("FIRMWARE_BUILD_ID", int(time.time())),
    ],
)
