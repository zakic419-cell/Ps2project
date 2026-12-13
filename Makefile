EE_BIN = keyboard.elf
EE_OBJS = main.o
EE_LIBS = -ldebug -lpad

all: $(EE_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
