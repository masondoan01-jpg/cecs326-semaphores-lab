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
# CC = the compiler I am using
# CFLAGS = compiler checks/flags every step of compilation 
#  -Wall    :  enables all common warnings which is great for catchin early bugs 
#  -g       :  enables symbols for debugging (gbd access)
# LIBS = libraries needed at the end of compilation
#  -lrt     : required for shared memory (shm_open, shm_unlink)
#  -pthread : required for semaphores (sem_open, sem_wait, etc.)
# DEPS   = header files that ALL source files depend on.
#          If either header changes, everything gets recompiled.


CC   =   gcc
CFLAGS  =  -Wall -g
LIBS = -lrt -pthread
DEPS = dungeon_info.h dungeon_settings.h

# Main Target : will build all four .c executables
all: game barbarian wizard rogue

#game launcher : launch creates forks and executes the three character processess
# Depends on game.c, dungeon.o, and both header files.
# dungeon.o is listed after game.c because compile order matters
# dungeon.o depends on our code, not the other way around.
game: game.c dungeon.o
  $(CC) $(CFLAGS) game.c dungeon.o -o game $(LIBS)  

# barbarian: character process for barbarian
babarian: barbarian.c
  $(CC) $(CFLAGS) barbarian.c -o barbarian $(LIBS) 

# wizard: character process for wizard
wizard: wizard.c
   $(CC) $(CFLAGS) wizard.c -o wizard $(LIBS)

# rogue: character process for rogue
rogue: rogue.c
  $(CC) $(CFLAGS) rogue.c -o rogue $(LIBS)
