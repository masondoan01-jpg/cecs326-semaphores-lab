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
    float mid  = (high + low) / 2.0f;   /* (100+0)/2 = 50

    /* set initial guess and sentinel */
    dungeon->rogue.pick      = mid; /* Rogue intial guess is mid */
    dungeon->trap.direction  = 't'; /* 't' = we made a guess, waiting for dungeon response */

    /* keep searching until '-' (success) or dungeon stops running */
    while (dungeon->running && dungeon->trap.direction != '-') {
        /* not sure what to comment here */
        if (dungeon->trap.direction == 't') {
            /* dungeon hasn't responded yet - wait a tick */
            usleep(TIME_BETWEEN_ROGUE_TICKS);
            continue;
        }

        if (dungeon->trap.direction == 'u') {
            low = mid;        /* too low - raise lower bound  */
        } else if (dungeon->trap.direction == 'd') {
            high = mid;       /* too high - lower upper bound */
        }

        /* calculate new midpoint and update guess */
        mid                     = (high + low) / 2.0f;
        dungeon->rogue.pick     = mid;
        dungeon->trap.direction = 't'; /* reset sentinel for next response */

        usleep(TIME_BETWEEN_ROGUE_TICKS);
    }

    if (dungeon->trap.direction == '-') {
        printf("[Rogue] Lock picked! Pick value: %f\n", mid);
    } else {
        printf("[Rogue] Lock picking timed out.\n");
    }
}
