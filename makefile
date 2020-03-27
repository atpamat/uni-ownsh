CC=gcc
BINDIR=bin
SRCDIR=src
INCDIR=include
RELEASEFLAGS= #-Wall -Wextra -Werror
CFLAGS= -std=c11 $(RELEASEFLAGS) -I$(BINDIR)

LDLIBS= -lreadline
LDFLAGS=

_DEPS = ownsh.h ownsh_util.h ownsh_readline.h ownsh_internal_cmds.h
DEPS = $(patsubst %,$(INCDIR)/%,$(_DEPS))

_OBJ = ownsh_all.o ownsh_util.o ownsh_internal_cmds.o ownsh_readline.o
OBJ = $(patsubst %,$(BINDIR)/%,$(_OBJ))

$(BINDIR)/ownsh: $(OBJ)
	$(CC) -c -o $(BINDIR)/ownsh.o ownsh.c $(CFLAGS) $(LDLIBS) $(LDFLAGS)
	$(CC) -o $@ $(BINDIR)/ownsh.o $^ $(CFLAGS) $(LDLIBS) $(LDFLAGS)

$(BINDIR)/%.o: $(SRCDIR)/%.c $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS) $(LDLIBS)

.PHONY: clean

clean:
	rm -f $(BINDIR)/*.o
