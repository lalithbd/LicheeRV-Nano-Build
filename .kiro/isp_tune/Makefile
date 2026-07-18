# ISP Tune tool - build statically linked for LicheeRV Nano
# Run from SDK root after: source build/envsetup_soc.sh && defconfig sg2002_licheervnano_sd

CROSS_COMPILE ?= riscv64-unknown-linux-musl-
CC = $(CROSS_COMPILE)gcc

SDK_ROOT = $(shell cd ../.. && pwd)
MW_PATH = $(SDK_ROOT)/middleware/v2

CFLAGS = -Os -static
CFLAGS += -I$(MW_PATH)/modules/isp/include/sg200x
CFLAGS += -I$(MW_PATH)/modules/isp/include/common
CFLAGS += -I$(MW_PATH)/include
CFLAGS += -I$(MW_PATH)/include/isp/sg200x
CFLAGS += -I$(MW_PATH)/include/linux

LDFLAGS = -static
LDFLAGS += -L$(MW_PATH)/lib
LDFLAGS += -L$(MW_PATH)/lib/3rd

LIBS = -lisp -lisp_algo -lae -lawb -laf
LIBS += -lsys -lvpu -lsns_ov5647
LIBS += -lcvi_bin -lcvi_bin_isp
LIBS += -lm -lpthread -ldl

TARGET = isp_tune

all: $(TARGET)

$(TARGET): isp_tune.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS) $(LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
