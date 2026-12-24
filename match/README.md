# Matching build of libmeegotouchhome 1.3.2 (Harmattan PR1.3)

`src/libmeegotouchhome` is Nokia's own tag 1.3.2-1, taken from the Software Heritage copy of
gitorious.org/meegotouch/meegotouch-home. Built with the Madde gcc 4.4.1 it gives the same machine
code as the library on the N9: no code word of `.text` differs, exports and strings are the same.

    ./meegotouch-headers.sh     # libmeegotouch 0.25.10 headers over the older SDK ones
    cd lib                      # copy the original into target/ first
    make rescan && make -j3     # split the original, compile ours
    make lib checklib textcmp

Build facts:

- `-O2 -fPIC -fno-omit-frame-pointer`, plus `-fno-strict-overflow` (`-fwrapv` gives the same code).
- `BENCHMARKS_ON` is defined, `debian/rules` turns it on.
- The library needs libmeegotouch 0.25.x: `setAcceptGesturesFromAnyDirection()` and
  `MDesktopEntry::readDesktopFile()` are not in the SDK headers.
- `lib/src/homescreenadaptor.*` is qdbusxml2cpp output; qmake normally writes it.
- `quickreport.py` still lists three functions. Only the reference names differ there
  (GOT entries of static functions); `make textcmp` shows the code is the same.
- Only the C runtime start code (28 bytes) comes from another toolchain build.

The home app on the device, `/usr/bin/meegotouchhome` 1.3.3 from meegotouchhome-nokia, is a
different, closed program that uses this library. It is not here.
