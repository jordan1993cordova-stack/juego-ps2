EE_BIN = juego.elf
EE_OBJS = main.o
EE_LIBS = -lpad -lgskit -ldmakit -lc -lm
EE_CFLAGS = -D_EE -O2 -G0 -Wall

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
