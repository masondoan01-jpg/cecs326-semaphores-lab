/*
 * rogue.c
 * CECS 326 - Dungeon Game Lab 2
 * Student: Mason Doan 030244914
 *
 * RPG:
 * The Rogue is a cunning character within the dungeon. It is an expert in lock picking.
 * Each round the dungeon sends the Rogue to pick a lock using binary search approach.
 * The Rogue guesses a float value and adjusts its guesses based on the directional feedback from the trap.
 * At the end of the Dungeon, the Rogue slips into the treasure room while the Barbarian/Wizard hold the levels accordingly.
 * It snags the treasure into the Company's spoils. 
 *
 * Description:
 * rogue.c runs as a separate child process launched by game.c
 * using fork() and exec(). It connects to existing shared memory
 * (the Dungeon struct) created by game.c using shm_open() and mmap()
 * Registers two signal handlers with sigaction():
 *   1. DUNGEON_SIGNAL (SIGUSR1) - binary searches a float into rogue.pick using
 *      trap.direction feedback ('u' go up, 'd' go down, '-' success)   
 *    2. SEMAPHORE_SIGNAL (SIGUSR2) - enters treasure room, copies treasure into spoils 
 * Process loops until dungeon->running is false, then cleans up and exits.
 */
#include <stdio.h>          /* standard input/output - enables printf()                              */
#include <stdlib.h>         /* standard library - enables exit()                                     */
#include <unistd.h>         /* Unix standard library - enables usleep() and pid_t                    */
#include <signal.h>         /* enables sigaction(), sigemptyset(), and constants like SIGUSR1        */
#include <sys/mman.h>       /* shared memory access - enables mmap() and munmap()                    */
#include <sys/stat.h>       /* permission mode constants that shm_open() relies on                   */
#include <fcntl.h>          /* provides O_RDWR flag used in shm_open() for read/write access         */
#include "dungeon_info.h"   /* our dep - Dungeon struct definition and shared memory/semaphore names */
#include "dungeon_settings.h" /* our dep - constants like DUNGEON_SIGNAL, SEMAPHORE_SIGNAL, timings  */

/* Globals */
/* signal handlers will need to handle them */
struct Dungeon *dungeon; /* allows us to do dungeon->enemy.health, global pointer to shared Dungeon struct */
                         /* global so signal handlers can access shared memory once signal arrives         */

void handle_dungeon_signal(int signum) {
    /* binary search bounds: 0 to MAX_PICK_ANGLE */
    float low  = 0.0f;
    float high = (float)MAX_PICK_ANGLE; /* 100 */
    float mid  = (high + low) / 2.0f;   /* the initial mid point is calculated by (100+0)/2 = 50 */

    /* set initial guess and sentinel */
    dungeon->rogue.pick      = mid; /* Rogue initial guess is mid */
    dungeon->trap.direction  = 't'; /* 't' = we made a guess, waiting for dungeon response */

    /* keep searching until '-' (success) or dungeon stops running */
    while (dungeon->running && dungeon->trap.direction != '-') {
        /* direciton is 't' means we made a guess but dungeon has not responded */
        /* continue skips back at the top of loop and wait another tick */
        if (dungeon->trap.direction == 't') {
            /* dungeon hasn't responded yet - wait a tick before checking again */
            usleep(TIME_BETWEEN_ROGUE_TICKS);  
            continue; /* go to the top of the loop */
        }
        /*dungeon responded so adjust binary search bounds based on the trap direction */ 
        if (dungeon->trap.direction == 'u') {
            low = mid;        /* too low - raise lower bound to mid */
        } else if (dungeon->trap.direction == 'd') {
            high = mid;       /* too high - lower upper bound to mid */
        }

        /* calculate new midpoint and update guess */
        mid = (high + low) / 2.0f;
        /* write new guess into shared memory so dungeon can check it */
        dungeon->trap.direction = 't'; /* reset sentinel for next response */
        /* wait on tick before checking direction again */
        dungeon->rogue.pick = mid;
        /* reset sentinel to 't' so I know when dungeon responds to this guess */
       
        usleep(TIME_BETWEEN_ROGUE_TICKS);
    }
    /* check why we exited the loop */
    if (dungeon->trap.direction == '-') {
        /* direction is '-' means lock was picked successfully */
        printf("[Rogue] Lock picked! Pick value: %f\n", mid);
    } else {
        /* dungeon->running went false - dungeon ended before lock could be picked */
        printf("[Rogue] Lock picking timed out.\n");
    }
}
/* this function handles how the Rogue enters the treasure room */
/* Triggered by SEMAPHORE_SIGNAL (SIGUSR2) */
void handle_semaphore_signal(int signum) {
    printf("[Rogue] Treasure room signal received! Entering Vault..\n");

    /* 1. Wait for 4 treasure characters to be filled by the dungeon */
    /* dungeon fills treasure[] one character at a time with brief pauses */
    /* treasure is not null terminated so we check manually each slot */
    while (dungeon->running) {
          if(dungeon->treasure[0] != '\0' &&
             dungeon->treasure[1] != '\0' &&
             dungeon->treasure[2] != '\0' && 
             dungeon->treasure[3] != '\0') {
             break; /* samething all 4 characters available -grab them */
          }
          usleep(10000); /* not ready so sleep briefly and check again */
    }

    /* 2. Copy all of 4 treasure characters into spoils */
    /* cannot use strcpy- treasure is not null terminated. similar scenario to strlen */
    /* I am going to copy exacty 4 bytes manually*/
    dungeon->spoils[0] = dungeon->treasure[0];
    dungeon->spoils[1] = dungeon->treasure[1];
    dungeon->spoils[2] = dungeon->treasure[2];
    dungeon->spoils[3] = dungeon->treasure[3];
  
    /* 3. Print confirmation %c prints a single character */
    printf("[Rogue] Treasure collected! Spoils: %c%c%c%c\n",
          dungeon->spoils[0], dungeon->spoils[1], 
          dungeon->spoils[2], dungeon->spoils[3]); 
}   /* end handle_semaphore_signal */
int main() {

    /* 1. Connect to shared memory */
    int shm_fd =shm_open(dungeon_shm_name, O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("[Rogue] shm_open failed");
        exit(1);
    }
    dungeon = mmap(NULL, sizeof(struct Dungeon), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (dungeon == MAP_FAILED) {
        perror("[Rogue] mmap failed");
        exit(1);
    }
    printf("[Rogue] Connected to Shared Memory.\n");

    /* 2. Register Signal Handlers */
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


    printf("[Rogue] Signal handlers registered. Ready for signals.\n");

    /* 3. Wait loop */
    /* dungeon->running so process exits when the dungeon tells it to         */
    /* usleep spares cpu usage so it doesnt infinitely use CPU (busy waiting) */
    while(dungeon->running) {
        usleep(10000); /* sleep 0.01 seconds, check again */
    }
    /* 4. Cleanup */
    printf("[Rogue] Dungeon Cleared. Cleaning up and exiting.\n");
    munmap(dungeon, sizeof(struct Dungeon)); /* opened using mmap. disconnect from shared memory  */
    close(shm_fd);                           /* opened using shm_open. close the file descriptor  */

    return 0; /* 0 means it returned successfully - no errors */
}
