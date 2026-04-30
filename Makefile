# Makefile for CECS 326 - Dungeon Game Lab 2
# Student: Mason Doan 030244914 
# 
# Description: 
# Builds the game, barbarian, wizard, rogue .c files
# Links dungeon.o (precompiled dungeon code provided by repo)
# Requirements: -lrt (shared memory) -pthread (semaphores)
# 
# using variables within my makefile allows me to 
# make updates to change compiler/flags within one place.
#
# CC      : the compiler I am using
# CFLAGS  : compiler checks/flags every step of compilation 
#            -Wall: enables all common warnings which is great for catching early bugs 
#            -g: enables symbols for debugging (gdb access)
# LIBS    : libraries needed at the end of compilation
#           -lrt: required for shared memory (shm_open, shm_unlink)
#           -pthread: required for semaphores (sem_open, sem_wait, etc.)
# DEPS    : header files that ALL source files depend on. If either header changes, everything gets recompiled.
CC     = gcc
CFLAGS = -Wall -g
LIBS   = -lrt -pthread
DEPS   = dungeon_info.h dungeon_settings.h

# Main Target : will build all four .c executables
all: game barbarian wizard rogue

#game launcher : launch creates forks and executes the three character processes
# Depends on game.c, dungeon.o, and both header files.
# dungeon.o is listed after game.c because compile order matters
# dungeon.o depends on our code, not the other way around.
game: game.c dungeon.o $(DEPS)
	$(CC) game.c dungeon.o -o game $(CFLAGS) $(LIBS)

# barbarian: character process for barbarian
# attacks enemies and holds lever 1 within the treasure room
barbarian: barbarian.c $(DEPS)
	$(CC) barbarian.c -o barbarian $(CFLAGS) $(LIBS)
 
# wizard: character process for wizard
# decodes caesar cipher spells and holds lever 2
wizard: wizard.c $(DEPS)
	$(CC) wizard.c -o wizard $(CFLAGS) $(LIBS)
 
# rogue: character process for rogue
# picks locks with binary search and collects the treasure
rogue: rogue.c $(DEPS)
	$(CC) rogue.c -o rogue $(CFLAGS) $(LIBS)

# Notes on compile command order:
# 1. $(CC)           - my compiler gcc runs first
# 2. source files    - gcc processes these to find all unresolved symbols
# 3. -o executable   - name the output file
# 4. $(CFLAGS)       - compiler behavior flags -Wall catches bugs, -g enables debugging
# 5. $(LIBS)         - libraries come last so gcc can resolve the symbols it found in step 2
 
# clean: removes all compiled executables to guarantee a fresh build
# Run with: make clean
clean:
	rm -f game barbarian wizard rogue
