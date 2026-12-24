"""Per-project settings shared by the tools."""
BINARY = "target/libmeegotouchhome.so.1.3.2"      # the original, stripped, prelinked
UNITS_START = 0x4c491b40  # crt code before
UNITS_END = 0x4c4ec3bc    # .fini follows
MOC_START = None
