# Wheelchair Gate - QNX 8.0 build.
# Run after sourcing the SDP environment (qnxsdp-env.sh / qnxsdp-env.bat).
#   make            -> x86_64 binaries in ./bin  (for the QEMU / VirtualBox target)
#   make ARCH=aarch64le  for an aarch64 target
ARCH ?= x86_64
QCC  ?= qcc -Vgcc_nto$(ARCH)
CFLAGS ?= -O2 -Wall -Wextra -I../core
BIN  := bin
PROGS := wc_joy wc_safety wc_drive wc_motor wc_naive wc_ctl wc_super
CORE := ../core/wc_core.c

all: $(addprefix $(BIN)/,$(PROGS))

$(BIN):
	mkdir -p $(BIN)

$(BIN)/wc_joy:    wc_joy.c    wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_joy.c $(CORE) -lm
$(BIN)/wc_safety: wc_safety.c wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_safety.c $(CORE) -lm
$(BIN)/wc_drive:  wc_drive.c  wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_drive.c $(CORE) -lm
$(BIN)/wc_motor:  wc_motor.c  wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_motor.c $(CORE) -lm
$(BIN)/wc_naive:  wc_naive.c  wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_naive.c $(CORE) -lm
$(BIN)/wc_ctl:    wc_ctl.c    wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_ctl.c $(CORE) -lm
$(BIN)/wc_super:  wc_super.c  wc_proto.h $(CORE) | $(BIN)
	$(QCC) $(CFLAGS) -o $@ wc_super.c $(CORE) -lm

clean:
	rm -rf $(BIN)
