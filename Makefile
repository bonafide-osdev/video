C_CODE = main.c
ASM_CODE = 
CLEAN = video.bin

all: video.bin

USER_BIN_FILE = video
INSTALL_BINS = video.bin

include $(BUILD_HELPERS)/Makefile.common
include $(BUILD_HELPERS)/Makefile.user
