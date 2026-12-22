TARGET = BREDOGEN
OBJS = src/main.o
INCDIR =
CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti -std=c++11
ASFLAGS = $(CFLAGS)
LIBS = -lstdc++ -lpspdebug -lpspdisplay -lpspctrl -lpspaudio -lpspge -lpspkernel
BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = BREDOGEN - COSMIC VOICE

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

src/main.o: src/font_ru.h
