TARGET = BREDOGEN
OBJS = src/main.o
INCDIR =
CFLAGS = -O2 -G0 -Wall -D_PSP_FW_VERSION=660
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti -std=c++11
ASFLAGS = $(CFLAGS)
LIBS = -lstdc++ -lpspdebug -lpspdisplay -lpspctrl -lpspaudio -lpspkernel
BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = BREDOGEN - COSMIC VOICE
PSP_EBOOT_ICON = assets/ICON0.PNG

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
