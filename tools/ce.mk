# eMbedded Visual Tools 3.0 under Wine, with the HPC and Pocket PC SDKs.
CE_PREFIX ?= /mnt/scratch/par386/build/evc3
wine = WINEPREFIX="$(CE_PREFIX)" WINEDEBUG=-all wine
win = $(subst /,\,$1)
out = build/ce/$(TARGET)
sdk = C:\evc3\cd2\HPC30SDK\INCLUDE
bin = C:\evc3\WCE\WCE300\BIN
lib = C:\evc3\POCKTSDK\PROGRAM FILES\LIB\ARM
compiler = CLARM.EXE
machine = ARM
arch = /DARM /D_ARM_ /QRarch4
libs = "$(lib)\COREDLL.LIB" "$(lib)\CORELIBC.LIB"
sources = $(wildcard src/core/*.c src/ce/*.c) src/ce/compat/runtime.c
ifeq ($(TARGET),hpc-sh3)
bin = C:\evc3\cd1\WCE\WCE200\BIN
compiler = SHCL.EXE
machine = SH3
arch = /DSHx /DSH3 /D_SH3_
version = 200
subsystem = 2.00
sources += src/ce/compat/arith.c
libs =
# Windows CE 2.0 on the 360LX uses different ordinals from the H/PC SDK.
imports = $(out)/coredll.lib
else ifeq ($(TARGET),hpc-arm)
version = 211
subsystem = 2.11
else ifeq ($(TARGET),winmobile-arm)
sdk = C:\evc3\POCKTSDK\PROGRAM FILES\INCLUDE
version = 300
subsystem = 4.20
arch += /DWIN32_PLATFORM_PSPC=300
libs += "$(lib)\AYGSHELL.LIB"
else
$(error Unknown TARGET)
endif

objects = $(patsubst src/%.c,$(out)/%.obj,$(sources))
headers = $(wildcard src/core/*.h src/core/*.inc src/ce/*.h src/ce/compat/*.h src/palm/*.h)
.PHONY: all
all: $(out)/Par386.exe

$(out)/core/%.obj: arch += /Dnear=near_par /Dfar=far_par
$(out)/%.obj: src/%.c $(headers) tools/ce.mk
	@mkdir -p $(@D)
	@$(wine) "$(bin)\$(compiler)" /nologo /c /W3 /O2 /Gy /DUNICODE /D_UNICODE /D_CRTIMP= \
		/DPAR_CE /D__restrict__= /Dinline=__inline /D__inline__=__inline /DUNDER_CE=$(version) /D_WIN32_WCE=$(version) $(arch) \
		/I"$(sdk)" /I"src\ce\compat" /I"src\core" /I"src\ce" /I"src\palm" \
		/Fo"$(call win,$@)" "$(call win,$<)"

$(out)/ce/game.obj: src/palm/main.c

$(out)/coredll.lib: src/ce/compat/coredll.def tools/ce.mk
	@mkdir -p $(@D)
	@$(wine) "$(bin)\LIB.EXE" /nologo /machine:SH3 /def:"$(call win,$<)" /out:"$(call win,$@)"

$(out)/icon.res: tools/ce_icon.py tools/mkicon.py
	@mkdir -p $(@D)
	python3 -B $< $@

$(out)/Par386.exe: $(objects) $(imports) $(out)/icon.res
	@$(wine) "$(bin)\LINK.EXE" /nologo /subsystem:windowsce,$(subsystem) /machine:$(machine) \
		/entry:WinMain /nodefaultlib /opt:ref /stack:0x40000 /out:"$(call win,$@)" \
		$(foreach file,$^,"$(call win,$(file))") $(libs)
