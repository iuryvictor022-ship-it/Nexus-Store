TITLE       := Nexus-Store
VERSION     := 1.01
TITLE_ID    := NXSS00001
CONTENT_ID  := IV0000-NXSS00001_00-NEXUSSTORE000001
TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
BUILD_DIR   := build
CC          := clang
CXX         := clang++
LD          := ld.lld
PKGTOOL     := $(TOOLCHAIN)/bin/linux/PkgTool.Core
LIBMODULES  := $(wildcard sce_module/*)
CREATE_GP4  := $(TOOLCHAIN)/bin/linux/create-gp4
CREATE_FSELF:= $(TOOLCHAIN)/bin/linux/create-fself
LIBS        := -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSDL2
CFLAGS      := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include
CXXFLAGS    := $(CFLAGS) -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS     := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o

.PHONY: all clean verify
all: verify $(CONTENT_ID).pkg

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR) sce_sys

$(BUILD_DIR)/main.o: src/main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

# OpenOrbis create-fself writes the final SELF directly to the --eboot path.
eboot.bin: $(BUILD_DIR)/main.o
	$(LD) $(BUILD_DIR)/main.o -o $(BUILD_DIR)/nexus.elf $(LDFLAGS)
	test -s $(BUILD_DIR)/nexus.elf
	$(CREATE_FSELF) -in=$(BUILD_DIR)/nexus.elf -out=$(BUILD_DIR)/nexus.oelf --eboot "$@" --paid 0x3800000000000011
	test -s "$@"

sce_sys/param.sfo: Makefile
	$(PKGTOOL) sfo_new $@
	$(PKGTOOL) sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKGTOOL) sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKGTOOL) sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKGTOOL) sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKGTOOL) sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKGTOOL) sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKGTOOL) sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png $(LIBMODULES)
	$(CREATE_GP4) -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(CONTENT_ID).pkg: pkg.gp4
	$(PKGTOOL) pkg_build $< .

verify: eboot.bin sce_sys/param.sfo sce_sys/icon0.png
	test -s eboot.bin
	test -s sce_sys/param.sfo
	test -s sce_sys/icon0.png

clean:
	rm -rf $(BUILD_DIR) eboot.bin pkg.gp4 $(CONTENT_ID).pkg sce_sys/param.sfo
