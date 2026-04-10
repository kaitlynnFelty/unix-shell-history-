# Lab5 Makefile
# Author Name: Kaitlynn Felty
#####################################################
#Global Variables
#####################################################
CC=gcc
LD=ld
WARNS=-Wall -Wextra -pedantic
CFLAGS=-g3 ${WARNS}
LIBS=

#shell is executable want built, rest are handy things
all: tags headers shell

#Headers and tags
headers: *.c tags
	 ./headers.sh
tags: *.c
	ctags -R .
#Build rule for shell executable
shell: shell.o
	${CC} -g -o $@ $^ ${LIBS}
#Build object file from shell.c
shell.o: shell.c
	${CC} -g -c $<
#Master compiler rule for .o files
%.o:%.c *.h
	${CC} ${CFLAGS} -c $< -o $@
#Clean: removes all created dependency files so that all files are forced to recompile
clean:
	rm -f shell *.o
