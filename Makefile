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

CC   =   gcc
CFLAGS  =  -Wall -g
LIBS = -lrt -pthread

# Main Target : will build all four .c executables
all: game barbarian wizard rogue

#game launcher : launch creates forks and executes the three character processess
game: game.c dungeon.o
