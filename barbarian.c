# barbarian.c for CECS 326 - Dungeon Game Lab 2
# Student: Mason Doan 030244914 
# 
# Description: 
# barbarian.c runs as a separate child process which is launched via game.c using fork() and exec().
# It is responsible for connecting to existing shared memory (dungeon struct) created by game.c
# Registers two signal handlers with sigaction():
# 1. DUNGEON_SIGNAL 
# 2. SEMAPHORE_SIGNAL
# Process will loop until dungeon->running is false (set by dungeon)
# *Cleans and exits*

