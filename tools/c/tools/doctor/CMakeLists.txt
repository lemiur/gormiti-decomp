# doctor links the slot tool's library for the slot-health lines (doctor.py imports tools/slot.py the same way), and
# download_tool's for --fix toolchain (dt_get, the zip unpacking).
shsm_add_tool(doctor LIBS tool_slot tool_download_tool)
