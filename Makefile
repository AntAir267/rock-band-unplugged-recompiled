# Rock Band Unplugged native, built on the AntStation Toolkit's PSP layer, pinned as the submodule third_party/antstation
# (v0.7.0). Rock Band's own parts: game/rbu.c (hooks, settings rows, Xbox prompts, test aids) and config/ (translator
# patches, extra entries, the supported disc). Moving to a newer toolkit is moving the pin, then running the checks again.
BIN   = rbu
ELF  ?= $(HOME)/.local/share/rbu-native/elf/EBOOT.elf
SHARE = $(HOME)/.local/share/rbu-native
NAME  = Rock Band Unplugged
ANTSTATION ?= third_party/antstation
PSP_THIRD  ?= $(CURDIR)/third_party
include $(ANTSTATION)/psp/psp.mk
