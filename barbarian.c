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
    printf("[Barbarian] got signal! Copying enemy health into attack.\n");
    dungeon->barbarian.attack = dungeon->enemy.health;
    printf("[Barbarian] Combat engaged! Enemy health %d copied to attack.\n", dungeon->barbarian.attack);
}

/* This function handles how barbarian opens the treasure room via lever_one */
void handle_semaphore_signal (int signum){
    printf("[Barbarian] treasure room signal received! Grabbing Lever 1.\n");
    /* 1. grab lever */
    sem_wait(lever_one);
    printf("[Barbarian] Holding Lever 1! Waiting for Rogue to collect treasure...\n");
    
    /* 2. Wait while Rogue collects the treasure                                           */
    /* While dungeon running is true, dungeon fills treasure with one character at a time. */
    /* Rogue waits for the 4 characters, then copies treasure into spoils                  */
    while (dungeon->running) {
      /* We check for slots individually since we cannot rely on null terminator.                                        */
      /* For example, strlen walks through char array one slot at a time until it reaches '\0'                           */
      /* treasure and spoils are not null terminated. Dungeon fills exactly 4 characters and never adds '\0' at the end. */
      /* Check for each slot manually. != '\0' means "not empty" if a slot has '\0' it means dungeon not filled entirely */                                                                                  
      if (dungeon->spoils[0] != '\0' &&
          dungeon->spoils[1] != '\0' &&
          dungeon->spoils[2] != '\0' &&
          dungeon->spoils[3] != '\0') {
          break;  /* all four characters have been found - exit loop */
      }
      usleep(10000); /* The 4 characters not yet received. Not done yet so sleep briefly and check again */
    }
  
    /* 3. release lever */
    sem_post(lever_one);
    printf("[Barbarian] Rogue Claimed The Treasure! Lever 1 Released!.\n");
}

int main() {
    /* 1. Connect to shared memory                                       */
    /* shm_open finds the shared memory by name and returns a file (int) */
    /* O_RDWR flag allows us to read and write to shared memory.         */
    /* 0666 sets permissions so all processes and read and write.        */
    int shm_fd = shm_open(dungeon_shm_name, O_RDWR, 0666);
    if (shm_fd == -1) {
        /* -1 means shm_open failed. Print error and exit */
        perror("[Barbarian] shm_open failed!");
        exit(1);
    }

    /* mmap maps the shared memory into this process so we can use it as a pointer */
    /* NULL means we let the OS pick which memory address */
    /* sizeof (Dungeon) map the necessary amount of bytes to fit one Dungeon struct */
    /* PROT_READ | WRITE allows us to read/write to it */
    /* shm_fd the file descriptor from shm_open */
    /* 0 start at the intial index in shared memory */
    dungeon = mmap(NULL, sizeof(struct Dungeon), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (dungeon == MAP_FAILED) {
        perror("[Barbarian] mmap failed");
        exit(1);
    }
    printf("[Barbarian] Connected to Shared Memory.\n");

    /* 2. Open the semaphore(lever one) */
    /* sem_open function finds a semaphore by name and opens a connection to it                                        */
    /* dungeon_lever_one is the name LeverOne from dungeon_info.h, 0 means no special flags - open exisiting semaphore */
    lever_one = sem_open(dungeon_lever_one, 0);
    if (lever_one == SEM_FAILED) {
        perror("[Barbarian] sem_open failed");
        exit(1);
    }
    printf("[Barbarian] Lever One opened Successfully.\n");

    /* 3. Register Signal Handlers                                      */
    /*Tells the OS which function to run when a certain signal arrives  */
    /* sa_handler determines which function to call when signal arrives */
    /* sa_flags - RESTART retries interrupted system calls              */
    /* sigemptyset clears it, no signals blocked                        */
    /* sigaction registers handler with OS                              */
    struct sigaction sa_dungeon;
    sa_dungeon.sa_handler = handle_dungeon_signal;
    sa_dungeon.sa_flags = SA_RESTART;
    sigemptyset(&sa_dungeon.sa_mask);
    sigaction(DUNGEON_SIGNAL, &sa_dungeon, NULL); 

    struct sigaction sa_semaphore;
    sa_semaphore.sa_handler = handle_semaphore_signal;
    sa_semaphore.sa_flags = SA_RESTART;
    sigemptyset(&sa_semaphore.sa_mask);
    sigaction(SEMAPHORE_SIGNAL, &sa_semaphore, NULL);

    printf("[Barbarian] Signal handlers registered. Ready for signals.\n");

    /* 4. Wait for signals to arrive                                          */
    /* dungeon->running so process exits when the dungeon tells it to         */
    /* usleep spares cpu usage so it doesnt infinitely use CPU (busy waiting) */
    sleep(1);
    while(dungeon->running) {
        usleep(10000); /* sleep 0.01 seconds, check again */
    }
    /* 5. clean up and disconnect from all opened       */
    /* print first then close everything to avoid error */
    printf("[Barbarian] Dungeon Cleared. Cleaning up and exiting.\n");
    sem_close(lever_one);                    /*opened using sem_open. disconnect from semaphore   */
    munmap(dungeon, sizeof(struct Dungeon)); /* opened using mmap. disconnect from shared memory  */
    close(shm_fd);                           /* opened using shm_open. close the file descriptor  */
    
   
    return 0; /* 0 means it returned successfully - no errors */
}
