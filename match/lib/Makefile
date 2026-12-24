# Matching build of libmeegotouchhome.so.1.3.2 (Harmattan PR1.3) from ../../src/libmeegotouchhome.
#
#   make            compile every unit into build/base/ (for objdiff)
#   make rescan     regenerate the unit split and build/target/ from the original library
#   make report     per-function objdiff match report (V=-v lists every non-100% function)
#   make lib        link build/libmeegotouchhome.so.1.3.2
#   make textcmp    compare .text and the strings of the linked library with the original
#   make checklib   compare its NEEDED, SONAME, exports and imports with the original
#
# Toolchain: the Harmattan Madde CodeSourcery 2009q3 gcc 4.4.1 (hard-float, armv7-a, neon).
MADDE    ?= $(HOME)/QtSDK/Madde
TC       ?= $(MADDE)/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-
SYSROOT  ?= $(MADDE)/sysroots/harmattan_sysroot_10.2011.34-1_slim
QTTOOLS  ?= $(MADDE)/tools/qt-tools_linux_2011-10-07_x86-64_qt4.7.4_mt0.22.12/bin
MOC      ?= $(QTTOOLS)/moc
MMOC     ?= $(QTTOOLS)/mmoc.pl
MGEN     ?= $(QTTOOLS)/mgen
OBJDIFF  ?= $(HOME)/MeeGo/libnokiaswipeextension/objdiff/target/release/objdiff-cli
LIBDIRS  ?= $(HOME)/MeeGo/pr13-baselibs/usr/lib $(HOME)/MeeGo/pr13-baselibs/lib \
            $(HOME)/MeeGo/arm-qemu-rm680-chroot/usr/lib $(HOME)/MeeGo/arm-qemu-rm680-chroot/lib
LIBDIRS  += $(HOME)/QtSDK/Madde/sysroots/harmattan_sysroot_10.2011.34-1_slim/usr/lib
SONAME   := libmeegotouchhome.so.1
ORIG     := target/libmeegotouchhome.so.1.3.2
SRC      := $(abspath ../../src/libmeegotouchhome)

.DEFAULT_GOAL := all
CXX      := $(TC)g++
DEFINES  := -DAPPLICATIONS_DIRECTORY=\"/usr/share/applications/\" -DM_XDG_DIR=\"/etc/xdg\" -D_REENTRANT -DQT_SHARED -DQT_NO_DEBUG \
            -DQT_DBUS_LIB -DQT_SVG_LIB -DQT_XML_LIB -DQT_OPENGL_LIB -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_CORE_LIB \
            -DBENCHMARKS_ON -DM_LIBRARY_NAME=\"libmeegotouchhome\" $(XDEFS)
# either -fno-strict-overflow or -fwrapv: the original never folds "size + 1 > alloc"
OPT      ?= -O2 -fPIC -fno-omit-frame-pointer -fno-strict-overflow -g
CXXFLAGS := --sysroot=$(SYSROOT) -pipe $(OPT) -Wno-psabi -Wall -W $(DEFINES)
Q        := $(SYSROOT)/usr/include/qt4
I        := $(SYSROOT)/usr/include
INCLUDES := -I$(SRC) -I$(CURDIR)/src -I$(CURDIR)/build/moc -I$(CURDIR)/../meegotouch -I$(I)/contextsubscriber -I$(I)/contentaction \
            -I$(Q) $(foreach m,QtCore QtGui QtDBus QtXml QtSvg QtOpenGL QtNetwork,-I$(Q)/$(m))

UNITS    := $(shell python3 -c 'import json;print(" ".join(json.load(open("tools/units.json"))))')
SRCS     := $(filter-out moc_% gen_%,$(UNITS))
# src/ here only holds homescreenadaptor, which qmake generated from the D-Bus XML
hdr       = $(firstword $(wildcard $(SRC)/$(1).h src/$(1).h))
MOCS     := $(patsubst moc_%,%,$(filter moc_%,$(UNITS)))
GENS     := $(patsubst gen_%data,%,$(filter gen_%,$(UNITS)))
MMOCS    := $(filter %style %model,$(MOCS))
HDRS     := Makefile $(wildcard $(SRC)/*.h src/*.h)
BASE     := $(UNITS:%=build/base/%.o)
all: $(BASE)

vpath %.cpp $(SRC) src
$(SRCS:%=build/base/%.o): build/base/%.o: %.cpp $(HDRS)
	@mkdir -p build/base
	cd $(dir $<) && $(CXX) -c $(CXXFLAGS) $(INCLUDES) -o $(CURDIR)/$@ $(notdir $<)
$(filter-out $(SRCS:%=build/base/%.o),$(BASE)): build/base/%.o: build/moc/%.cpp $(HDRS)
	@mkdir -p build/base
	$(CXX) -c $(CXXFLAGS) $(INCLUDES) -o $@ $<

define MOC_RULE
build/moc/moc_$(1).cpp: $(call hdr,$(1)) Makefile
	@mkdir -p build/moc
	cd $$(dir $$<) && $(if $(filter $(1),$(MMOCS)),$$(MMOC),$$(MOC)) $$(DEFINES) $$(INCLUDES) $$(notdir $$<) -o $$(CURDIR)/$$@
endef
$(foreach u,$(MOCS),$(eval $(call MOC_RULE,$(u))))
define GEN_RULE
build/moc/gen_$(1)data.cpp: $(call hdr,$(1)) Makefile
	@mkdir -p build/moc
	cd $$(dir $$<) && $$(MGEN) $(if $(filter %style,$(1)),--style,--model) $$(notdir $$<) $$(CURDIR)/build/moc/
endef
$(foreach u,$(GENS),$(eval $(call GEN_RULE,$(u))))

rescan:
	@mkdir -p build
	python3 tools/funcscan.py $(ORIG) > build/funcscan.log
	python3 tools/mkunits.py > build/mkunits.log
	python3 tools/gen_target.py $(ORIG) tools/units.json build/target > build/target.log
	@grep -h "unknown': [1-9]\|text pointer" build/target.log || true
report: all
	python3 tools/objdiff_json.py
	$(OBJDIFF) report generate -p . -o build/report.json
	python3 tools/report.py build/report.json $(V)

# Objects in .text order of the original, libraries in its NEEDED order.
lib: build/libmeegotouchhome.so.1.3.2
build/libmeegotouchhome.so.1.3.2: $(BASE) tools/linklibs.py
	$(CXX) --sysroot=$(SYSROOT) -shared -Wl,-soname,$(SONAME) -Wl,--allow-shlib-undefined -o $@ $(BASE) \
	  $$(python3 tools/linklibs.py $(ORIG) $(LIBDIRS)) -L$(SYSROOT)/usr/lib $(foreach d,$(LIBDIRS),-Wl,-rpath-link,$(d))
checklib: build/libmeegotouchhome.so.1.3.2
	python3 tools/cmplib.py $(ORIG) $< $(LIBDIRS) $(SYSROOT)/usr/lib $(SYSROOT)/lib

# whole-.text comparison of the linked libraries
textcmp: build/libmeegotouchhome.so.1.3.2
	python3 tools/textcmp.py $(ORIG) $<
	python3 tools/strdiff.py $(ORIG) $<

.PHONY: all rescan report lib checklib textcmp
.PRECIOUS: build/moc/%.cpp
