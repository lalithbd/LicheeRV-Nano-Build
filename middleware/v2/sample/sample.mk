################# select sensor type for your sample ###############################
SENSOR0_TYPE ?= SONY_IMX327_MIPI_2M_30FPS_12BIT
SENSOR1_TYPE ?= SONY_IMX327_MIPI_2M_30FPS_12BIT

SNS_LIB = -lsns_full

COMMON_DIR ?= $(PWD)/../common

CFLAGS += -DSENSOR0_TYPE=$(SENSOR0_TYPE)
CFLAGS += -DSENSOR1_TYPE=$(SENSOR1_TYPE)

# Sensor object defines — hardcoded for OV5647 build
CFLAGS += -DSENSOR_OV_OV5647
CFLAGS += -DSENSOR_GCORE_GC4653
CFLAGS += -DSENSOR_OV_OV2685
CFLAGS += -DSENSOR_OV_OS04A10
CFLAGS += -DSENSOR_SMS_SC035GS
CFLAGS += -DSENSOR_LONTIUM_LT6911

ifeq ($(DEBUG), 1)
CFLAGS += -g -O0
endif

ifeq ($(SAMPLE_STATIC), 1)
ELFFLAGS += -static
endif

#########################################################################
COMM_SRC := $(wildcard $(COMMON_DIR)/*.c)
COMM_OBJ := $(COMM_SRC:%.c=%.o)
COMM_INC := $(COMMON_DIR)
COMM_DEPS = $(COMM_SRC:.c=.d)
