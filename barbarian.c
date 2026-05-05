/*
 * barbarian.c
 * CECS 326 - Dungeon Game Lab 2
 * Student: Mason Doan 030244914
 *
 * RPG:
 * The Barbarian is a warrior character within the dungeon with a brute no nonsense fighting style.
 * Each round the dungeon sends the Barbarian into combat with the enemy.
 * The Barbarian gauges the enemy's health and matches its power. Once at the end of the dungeon, 
 * The Barbarian holds 1 of 2 levers that opens and holds the vault door to the treasure room. 
 * The Barbarian continues to hold vault door for rogue to access and collect the treasure. 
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
#include <stdio.h>          /* standard input/output - enables printf()                            */
#include <stdlib.h>         /* standard library - enables exit()                                   */
#include <unistd.h>         /* Unix standard library - enables usleep() and pid_t                  */
#include <signal.h>         /* enables sigaction(), sigemptyset(), and constants like SIGUSR1      */
#include <sys/mman.h>       /* shared memory access - enables mmap() and munmap()                  */
#include <sys/stat.h>       /* permission mode constants that shm_open() relies on                 */
#include <fcntl.h>          /* provides O_RDWR flag used in shm_open() for read/write access       */
#include <semaphore.h>      /* provides sem_t, sem_open(), sem_wait(),sem_post(), and sem_close()  */
#include "dungeon_info.h"   /* our dep - Dungeon struct definition and shared memory/semaphore names */
#include "dungeon_settings.h" /* our dep - constants like DUNGEON_SIGNAL, SEMAPHORE_SIGNAL, timings */

/* Globals */
/* signal handlers will need to handle them */
struct Dungeon *dungeon; /* allows us to do dungeon->enemy.health, global pointer to shared Dungeon struct */
                         /* global so signal handlers can access shared memory once signal arrives         */
sem_t *lever_one;        /* allows us to sem_wait(lever_one), global pointer to lever one semaphore        */
                         /* global so handle_semaphore_signal can call sem_wait() and sem_post() on it     */

/* This function handles barbarian combat within the dungeon. It runs every combat round triggered by SIGUSR1                             */
/* dungeon says to go to shared memory, locate the barbarian struct and determine enemy health, find and copy into barbarian attack field */
/* print statement that returns integer to ensure signal actually arrives and determines what values are written in shared memory         */
void handle_dungeon_signal (int signum){
    dungeon->barbarian.attack = dungeon->enemy.health;
    printf("[Barbarian] Combat engaged! Enemy health %d copied to attack.\n", dungeon->barbarian.attack);
}

/* This function handles how barbarian opens the treasure room via lever_one */
void handle_semaphore_signal (int signum){
    sem_wait(lever_one);
    printf("[Barbarian] Holding Lever 1! Waiting for Rogue to collect treasure.\n");
    while (dungeon->running) {
      if (dungeon->spoils[0] != '\0' &&
          dungeon->spoils[1] != '\0' &&
          dungeon->spoils[2] != '\0' &&
          dungeon->spoils[3] != '\0') {
          break;  /* all four characters have been found - exit loop */
      }
      usleep(10000);
    }
    sem_post(lever_one);
    printf("[Barbarian] Rogue Claimed The Treasure! Lever 1 Released!.\n");
}

int main() {

    /*Connect to shared memory */
    int shm_fd = shm_open(dungeon_shm_name, O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("[Barbarian] shm_open failed!");
        exit(1);
    }
    
    dungeon = mmap(NULL, sizeof(struct Dungeon), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (dungeon == MAP_FAILED) {
        perror("[Barbarian] mmap failed");
        exit(1);
    }
    printf("[Barbarian] Connected to Shared Memory.\n");

    lever_one = sem_open(dungeon_lever_one, 0);
    if (lever_one == SEM_FAILED) {
        perror("[Barbarian] sem_open failed");
        exit(1);
    }
    printf("[Barbarian] Semaphore Launched Successfully.\n");
}
