CC = gcc
CFLAGS = -Wall -Wextra -std=c11 $(shell pkg-config --cflags gtk+-3.0)
LDFLAGS = $(shell pkg-config --libs gtk+-3.0)
SRC = main.c gui.c gui_style.c type_dechet.c NoeudABR.c apport.c file.c pile.c stats.c
OBJ = $(SRC:.c=.o)
EXEC = centre_recyclage_gtk

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $(EXEC) $(OBJ) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(EXEC)
