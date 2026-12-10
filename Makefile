CC= gcc
CFLAGS= -Wall -Wextra -std=gnu11 -g
CLIBS= -ldl -lm -lSDL -lSDL_gfx
EXE= comparateur
OBJ= obj/
SRC= src/
INCL= include/
PLUG= plugins/

FILEC:= $(wildcard $(SRC)*.c)
FILEH:= $(wildcard $(INCL)*.h)
FILEO:= $(patsubst $(SRC)%.c,$(OBJ)%.o,$(FILEC))

FILEP:= $(patsubst %.c,%.so,$(wildcard $(PLUG)*.c))

all : $(EXE) $(FILEP)

$(EXE) : $(FILEO)
	$(CC) $(CFLAGS) -o $@ $^ $(CLIBS)

$(OBJ)%.o : $(SRC)%.c $(FILEH)
	@mkdir -p $(OBJ) resultats
	$(CC) $(CFLAGS) -I$(INCL) -o $@ -c $<

$(PLUG)%.so : $(PLUG)%.c $(INCL)structure.h
	$(CC) $(CFLAGS) -I$(INCL) -fPIC -shared -o $@ $<

plugins : $(FILEP)

run : all
	./$(EXE)

clean :
	rm -rf $(OBJ)*.o
	rm -rf $(EXE) $(PLUG)*.so

.PHONY : all plugins run clean
