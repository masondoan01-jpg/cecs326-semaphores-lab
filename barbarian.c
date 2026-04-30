/*
 * barbarian.c
 * CECS 326 - Dungeon Game Lab 2
 * Student: Mason Doan 030244914
 *
 * Description:
 * barbarian.c runs as a separate child process launched by game.c
 * using fork() and exec(). It connects to existing shared memory
 * (the Dungeon struct) created by game.c using shm_open() and mmap().
 * Registers two signal handlers with sigaction():
 *   1. DUNGEON_SIGNAL (SIGUSR1)  - copies enemy.health into barbarian.attack
 *   2. SEMAPHORE_SIGNAL (SIGUSR2) - holds lever one until Rogue collects treasure
 * Process loops until dungeon->running is false, then cleans up and exits.
 */
