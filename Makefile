# KITT K1 build and checks. The compiler and SDK come from the central
# qualified pair (see ~/aros-sdk); override AROS_SDK to use another pair.
AROS_SDK ?= $(HOME)/aros-sdk/hosted-x86_64/current
AROS_CC := $(AROS_SDK)/bin/x86_64-aros-gcc
OUT := .kitt-build
# KITTY drives the voice worker of aros-inference through its client source.
# The protocol is a source contract between the two repositories, not an ABI.
INFERENCE ?= $(HOME)/aros-inference
CFLAGS := -std=gnu99 -O2 -Wall -Wextra -Werror -Isrc
AROS_CFLAGS := $(CFLAGS) -Wno-pointer-sign
CLASS := src/kitt.c src/kitt-geometry.c src/kitt.h src/kitt-geometry.h

.PHONY: all check check-host check-hosted demo-hosted clean
all: $(OUT)/kitt-demo $(OUT)/kitt-check $(OUT)/kitty

$(OUT)/kitty: app/kitty.c $(CLASS) $(INFERENCE)/apps/voice-client.c $(INFERENCE)/apps/voice-client.h $(INFERENCE)/apps/voice-worker.h
	@mkdir -p $(OUT)
	$(AROS_CC) $(AROS_CFLAGS) -I$(INFERENCE)/apps app/kitty.c src/kitt.c src/kitt-geometry.c \
	    $(INFERENCE)/apps/voice-client.c -o $@
	git -C $(INFERENCE) describe --always --dirty > $(OUT)/kitty.inference-revision

$(OUT)/kitt-demo: demo/kitt-demo.c $(CLASS)
	@mkdir -p $(OUT)
	$(AROS_CC) $(AROS_CFLAGS) demo/kitt-demo.c src/kitt.c src/kitt-geometry.c -o $@

$(OUT)/kitt-check: tests/kitt-check.c $(CLASS)
	@mkdir -p $(OUT)
	$(AROS_CC) $(AROS_CFLAGS) tests/kitt-check.c src/kitt.c src/kitt-geometry.c -o $@

$(OUT)/geometry: tests/geometry.c src/kitt-geometry.c src/kitt-geometry.h
	@mkdir -p $(OUT)
	cc $(CFLAGS) -std=c99 tests/geometry.c src/kitt-geometry.c -o $@

check-host: $(OUT)/geometry
	$(OUT)/geometry

check-hosted: $(OUT)/kitt-check
	AROS_SDK=$(AROS_SDK) xvfb-run -a python3 tests/hosted.py --marker kitt_check $(OUT)/check $< SNAPSHOTS

demo-hosted: $(OUT)/kitt-demo
	AROS_SDK=$(AROS_SDK) xvfb-run -a python3 tests/hosted.py --marker kitt_demo $(OUT)/demo $< SWEEP SECONDS=6 SNAPSHOTS

check: check-host check-hosted demo-hosted

clean:
	rm -rf $(OUT)
