# Adds a "Set RTC" task to PlatformIO's PROJECT TASKS (under Custom).
Import("env")

env.AddCustomTarget(
    name="setrtc",
    dependencies=None,
    actions=['"$PYTHONEXE" "$PROJECT_DIR/tools/set_rtc.py"'],
    title="Set RTC",
    description="Set the DS3231 to official UTC from NRC Canada",
)
