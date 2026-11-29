NASM ?= nasm
# Compiler selection: prefer the HypeAI-targeted clang from the
# llvm-hypeai release (drop it at tools/llvm-hypeai or run
# ./tools/fetch-llvm-hypeai.sh); fall back to the system clang with the
# generic bare-metal triple.
HYPE_CLANG := $(wildcard tools/llvm-hypeai/bin/clang++)
ifeq ($(HYPE_CLANG),)
TRIPLE := x86_64-unknown-none-elf
else
TRIPLE := x86_64-unknown-hypeai
CXX := $(shell pwd)/tools/llvm-hypeai/bin/clang++
endif
CXX ?= clang++
ifeq ($(origin CXX),default)
ifeq ($(HYPE_CLANG),)
CXX := clang++
endif
endif
ifeq ($(origin CC),default)
CC := clang
endif
ifeq ($(origin LD),default)
LD := ld
endif
LD ?= ld
BUILD := build

CXXFLAGS := -I$(BUILD) --target=$(TRIPLE) -std=c++20 -Os -ffreestanding -fno-exceptions -fno-rtti \
	-fno-use-cxa-atexit -fno-threadsafe-statics -fno-stack-protector \
	-fno-pic -fno-pie -mno-red-zone -m64 -mcmodel=large -Wall -Wextra -I. \
	-Ithird_party/sqlite

CFLAGS := --target=$(TRIPLE) -Os -ffreestanding -fno-builtin \
	-fno-stack-protector -fno-pic -fno-pie -mno-red-zone -m64 -mcmodel=large \
	-w -isystem third_party/sqlite/freestanding -Ithird_party/sqlite \
	-DSQLITE_OS_OTHER=1 -DSQLITE_THREADSAFE=0 -DNDEBUG \
	-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_OMIT_WAL -DSQLITE_OMIT_UTF16 \
	-DSQLITE_OMIT_FOREIGN_KEY -DSQLITE_DEFAULT_MEMSTATUS=0

CC_SOURCES := $(shell find hcpp kernel -name '*.cc' ! -path 'kernel/userland/programs/*' 2>/dev/null | sort)
CC_OBJECTS := $(patsubst %.cc,$(BUILD)/%.o,$(CC_SOURCES))
C_SOURCES := $(shell find third_party -name '*.c' 2>/dev/null | sort)
C_OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES))
ASM_SOURCES := $(shell find kernel \( -name '*.asm' -o -name '*.S' \) ! -path 'kernel/entry.asm' ! -path 'kernel/userland/programs/*' 2>/dev/null | sort)
ASM_OBJECTS := $(patsubst %.asm,$(BUILD)/%.o,$(patsubst %.S,$(BUILD)/%.o,$(ASM_SOURCES)))
FONT_OBJECTS := $(BUILD)/fonts/hypeai-8x16_hpf.o
KERNEL_OBJECTS := $(BUILD)/entry.o $(CC_OBJECTS) $(C_OBJECTS) $(ASM_OBJECTS) $(FONT_OBJECTS)
KERNEL_HEADERS := $(shell find hcpp kernel third_party -name '*.hpp' -o -name '*.h' 2>/dev/null)

PYTHON ?= python3
FONT_ASSETS := $(BUILD)/fonts/hypeai-8x16_hpf.cc

# UEFI loader (BOOTX64.EFI): freestanding C++ compiled to COFF and linked
# by lld-link as an EFI application. No gnu-efi needed.
UEFI_CXXFLAGS := --target=x86_64-pc-windows-msvc -std=c++20 -Os \
	-ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector \
	-fshort-wchar -mno-red-zone -m64 -Wall -Wextra -I.
UEFI_SUPPORT_SOURCES := hcpp/memory.cc hcpp/sha256.cc hcpp/ecdsa.cc
UEFI_SUPPORT_OBJECTS := $(patsubst %.cc,$(BUILD)/uefi-support/%.o,$(UEFI_SUPPORT_SOURCES))
LLD_LINK ?= lld-link
UEFI_SB_KEY ?= /usr/share/ovmf/PkKek-1-snakeoil.key
UEFI_SB_CERT ?= /usr/share/ovmf/PkKek-1-snakeoil.pem
UEFI_SB_PASS ?= snakeoil
OVMF_SECUREBOOT_CODE ?= /usr/share/OVMF/OVMF_CODE_4M.snakeoil.fd
OVMF_SECUREBOOT_VARS ?= /usr/share/OVMF/OVMF_VARS_4M.snakeoil.fd
OVMF ?= C:/Program Files/qemu/share/edk2-x86_64-code.fd

.PHONY: all clean run test iso vdi usb uefi run-uefi test-uefi-secureboot

all: $(BUILD)/hypeai-os.img $(FONT_ASSETS)

$(BUILD):
	mkdir -p $@

$(BUILD)/stage1.bin: boot/stage1.asm | $(BUILD)
	$(NASM) -f bin $< -o $@

$(BUILD)/stage2.bin: boot/stage2.asm | $(BUILD)
	$(NASM) -f bin $< -o $@

$(BUILD)/entry.o: kernel/entry.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/%.o: %.asm | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/%.o: %.S | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/version_generated.h: tools/version.py | $(BUILD)
	python3 tools/version.py >/dev/null

$(BUILD)/fonts/%_hpf.cc: tools/fonts/%.psfu tools/fontc.py | $(BUILD)
	mkdir -p $(dir $@)
	$(PYTHON) tools/fontc.py $< --name $* --hpf $(BUILD)/fonts/$*.hpf --cc $@

$(BUILD)/%.o: %.cc $(KERNEL_HEADERS) $(BUILD)/version_generated.h | $(BUILD)
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c $(KERNEL_HEADERS) | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/fonts/%.o: $(BUILD)/fonts/%.cc | $(BUILD)
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/kernel.bin: $(KERNEL_OBJECTS) kernel/linker.ld
	$(LD) -nostdlib -z noexecstack -T kernel/linker.ld -Map=$(BUILD)/kernel.map -o $@ $(KERNEL_OBJECTS)
	$(PYTHON) tools/sign_kernel.py $@ --in-place

PAYLOAD_FILES := $(wildcard docs/wiki/*.md docs/research/*.md) cursor.png tools/fonts/ttf/Montserrat.ttf \
	$(wildcard payload/wallpapers/*.png payload/help/*.txt payload/fonts/* payload/music/*.mp3)

# One hybrid image: stage1/stage2 BIOS boot + hybrid MBR/GPT + FAT32 ESP
# (BOOTX64.EFI) for UEFI + HYPEDATA blob. Boots BIOS/CSM and UEFI alike.
$(BUILD)/hypeai-os.img: $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin \
		$(BUILD)/uefi/BOOTX64-signed.EFI tools/mkimage.py $(PAYLOAD_FILES)
	python3 tools/mkimage.py

run: all
	qemu-system-x86_64 -drive format=raw,file=$(BUILD)/hypeai-os.img \
		-device intel-hda -device hda-duplex,audiodev=snd0 -audiodev none,id=snd0 \
		-device sb16,audiodev=snd0 -device adlib,audiodev=snd0 \
		-device AC97,audiodev=snd0 \
		-device ES1370,audiodev=snd0 \
		-serial stdio -display none -no-reboot

$(BUILD)/hypeai-os.iso: $(BUILD)/hypeai-os.img tools/mkiso.py $(BUILD)/version_generated.h
	python3 tools/mkiso.py

iso: $(BUILD)/hypeai-os.iso

$(BUILD)/uefi/bootx64.o: boot/uefi/bootx64.cc boot/uefi/efi.hpp kernel/boot_info.hpp | $(BUILD)
	mkdir -p $(dir $@)
	$(CXX) $(UEFI_CXXFLAGS) -c $< -o $@

$(BUILD)/uefi-support/%.o: %.cc | $(BUILD)
	mkdir -p $(dir $@)
	$(CXX) $(UEFI_CXXFLAGS) -c $< -o $@

$(BUILD)/uefi/BOOTX64.EFI: $(BUILD)/uefi/bootx64.o $(UEFI_SUPPORT_OBJECTS)
	$(LLD_LINK) -subsystem:efi_application -entry:efi_main -nodefaultlib -out:$@ $^

$(BUILD)/uefi/BOOTX64-signed.EFI: $(BUILD)/uefi/BOOTX64.EFI
	@if command -v sbsign >/dev/null 2>&1 && command -v openssl >/dev/null 2>&1 && \
		[ -f "$(UEFI_SB_KEY)" ] && [ -f "$(UEFI_SB_CERT)" ]; then \
		openssl rsa -in "$(UEFI_SB_KEY)" -passin pass:$(UEFI_SB_PASS) \
			-out $(BUILD)/uefi/secureboot-dev.key >/dev/null 2>&1 && \
		chmod 600 $(BUILD)/uefi/secureboot-dev.key && \
		sbsign --key $(BUILD)/uefi/secureboot-dev.key --cert "$(UEFI_SB_CERT)" \
			--output $@ $< >/dev/null && \
		cp "$(UEFI_SB_CERT)" $(BUILD)/uefi/secureboot-dev-cert.pem && \
		echo "uefi secureboot=signed-dev"; \
	else \
		cp $< $@; \
		echo "uefi secureboot=unsigned (sbsign/key unavailable)"; \
	fi

# Kept as an alias: the hybrid image already carries the GPT + FAT32 ESP
# (EFI/BOOT/BOOTX64.EFI + EFI/HYPEAI/KERNEL.BIN) and boots UEFI as-is.
uefi: $(BUILD)/hypeai-os.img
	@echo "build/hypeai-os.img is hybrid: boots BIOS/CSM and UEFI; Secure Boot uses the development snakeoil chain when available."

# On Windows QEMU cannot open images under the Cyrillic repo path — copy
# the image to an ASCII path first (see docs/wiki/build-and-run.md), and
# -bios does not work there, so OVMF goes on a pflash drive.
run-uefi: $(BUILD)/hypeai-os.img
	qemu-system-x86_64 -drive if=pflash,format=raw,readonly=on,file="$(OVMF)" \
		-drive format=raw,file=$(BUILD)/hypeai-os.img \
		-serial stdio -display none -no-reboot

test-uefi-secureboot: $(BUILD)/hypeai-os.img
	./tools/test-uefi-secureboot.sh

$(BUILD)/hypeai-os.vdi: $(BUILD)/hypeai-os.img
	@if command -v VBoxManage >/dev/null 2>&1; then \
		VBoxManage convertfromraw --format VDI $(BUILD)/hypeai-os.img $(BUILD)/hypeai-os.vdi; \
	elif [ -x "/c/Program Files/Oracle/VirtualBox/VBoxManage.exe" ]; then \
		"/c/Program Files/Oracle/VirtualBox/VBoxManage.exe" convertfromraw --format VDI \
			"`cygpath -w $(BUILD)/hypeai-os.img`" "`cygpath -w $(BUILD)/hypeai-os.vdi`"; \
	else \
		echo "VBoxManage not found - attach build/hypeai-os.img as raw disk or install VirtualBox"; \
		exit 1; \
	fi

vdi: $(BUILD)/hypeai-os.vdi

usb: all
	@echo "Write build/hypeai-os.img to a USB stick (all data on it will be erased):"
	@echo "  Windows: Rufus -> select image -> 'DD Image' mode -> START"
	@echo "          or balenaEtcher -> Flash from file -> hypeai-os.img"
	@echo "  Linux:   dd if=build/hypeai-os.img of=/dev/sdX bs=4M status=progress conv=fsync"
	@echo "ONE image for everything: it boots BIOS/CSM (Legacy) and UEFI alike."
	@echo "For Secure Boot on physical machines, enroll build/uefi/secureboot-dev-cert.pem or re-sign with an enrolled key."
	@echo "Windows will show a ~64MB FAT32 partition on the stick: that is the"
	@echo "ESP half of the hybrid image (normal - do not format it)."

test: all
	./tools/test-qemu.sh

embedfont:
	$(PYTHON) tools/embed_ttf.py

embedcursor:
	$(PYTHON) tools/embed_cursor.py

clean:
	rm -rf $(BUILD)
	mkdir -p $(BUILD)
