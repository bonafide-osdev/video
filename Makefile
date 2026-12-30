MODULE_NAME = video
C_CODE = main.c screen.c text.c graphics.c windows.c
ASM_CODE =
CLEAN =
ALL_TARGETS =

LDOPTS = $(STAGING)/lib/libdevmgr.a $(STAGING)/lib/libdraw.a
ALL_OBJS = $(STAGING)/lib/libdevmgr.a $(STAGING)/lib/libdraw.a

include $(BUILD_HELPERS)/Makefile.user
