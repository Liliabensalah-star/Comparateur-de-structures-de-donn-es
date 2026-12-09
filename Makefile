# Makefile — Comparateur de structures de données (Groupe 8, ESGI 2A3)
# Écrit sur le modèle du cours (chapitre 12 : programmation modulaire).
#
#   make            compile le programme et les plugins
#   make plugins    compile seulement les plugins .so
#   make run        compile puis lance le programme
#   make clean      supprime tout ce qui a été compilé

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

# Un plugin par fichier de plugins/ : plugins/avl.c -> plugins/avl.so
FILEP:= $(patsubst %.c,%.so,$(wildcard $(PLUG)*.c))

all : $(EXE) $(FILEP)

$(EXE) : $(FILEO)
	$(CC) $(CFLAGS) -o $@ $^ $(CLIBS)

# Chaque .o dépend de son .c et des en-têtes : si un .h change, on recompile
$(OBJ)%.o : $(SRC)%.c $(FILEH)
	@mkdir -p $(OBJ) resultats
	$(CC) $(CFLAGS) -I$(INCL) -o $@ -c $<

# Plugin : -fPIC et -shared, comme dans le cours (chapitre 13)
$(PLUG)%.so : $(PLUG)%.c $(INCL)structure.h
	$(CC) $(CFLAGS) -I$(INCL) -fPIC -shared -o $@ $<

plugins : $(FILEP)

run : all
	./$(EXE)

clean :
	rm -rf $(OBJ)*.o
	rm -rf $(EXE) $(PLUG)*.so

.PHONY : all plugins run clean
