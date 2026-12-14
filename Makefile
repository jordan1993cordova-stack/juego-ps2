EE_BIN = juego.elf
EE_OBJS = main.o
EE_LIBS = -lpad -lgskit -ldmakit -lc -lm
EE_CFLAGS = -D_EE -O2 -G0 -Wall
EE_INCS = -I$(PS2SDK)/include -I$(PS2SDK)/ports/include -I$(PS2DEV)/gsKit/include
EE_LDFLAGS = -L$(PS2SDK)/ports/lib -L$(PS2SDK)/lib -L$(PS2DEV)/gsKit/lib

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
