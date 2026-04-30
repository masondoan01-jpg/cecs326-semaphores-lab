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
  $(CC) game.c dungeon.o -o game $(CFLAGS) $(LIBS)  

# barbarian: character process for barbarian
babarian: barbarian.c
  $(CC) barbarian.c -o barbarian $(CFLAGS) $(LIBS) 

# rogue: character process for rogue
rogue: rogue.c
  $(CC) rogue.c -o rogue $(CFLAGS) $(LIBS)

# wizard: character process for wizard
wizard: wizard.c
   $(CC) wizard.c -o wizard $(CFLAGS) $(LIBS)

# Notes/Comments: These character make blocks look very similar in structure
# 1. I have compiler gcc runs first 
# 2. Source and Object files run 
# 3. CFLAGS comes early to filter and catch any errors immediately gcc will seek what symbols need resolve
# 4. Libraries must come last to recheck and resolve!


# clean: removes all compiled executable to 
# guarantee clean build 
clean:
rm -f game barbarian rogue wizard
