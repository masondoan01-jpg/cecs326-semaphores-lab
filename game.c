/*
 * game.c
 * CECS 326 - Dungeon Game Lab 2
 * Student: Mason Doan 030244914
 *
 * RPG:
 * The Doan company consists of three Heroes: The Barbarian, Wizard, and Rogue.
 * They suddenly come across a treacherous dungeon where they must fight enemies.
 * Spells and lock picks advance the Heroes deeper into the dungeon. 
 * Decode an ancient barrier, and loot the contents within the treasure room.
 * Rogue claims the spoils while Barbarian and Wizard hold the levers opening the Locked treasure.
 *
 * Description:
 * Begin by creating shared memory for our character processes when they start up
 * create semaphores before characters attempt to open them
 * Fork and exec barbarian, wizard, rogue - launch process and give me PID
 * Sleep momentarily to give character processes time to start up and connect. 
 * Call RunDungeon which is the function responsible for PIDs
 * Wait for child processes to finish (waitpid)
 * Cleanup and unlink shared memory and semaphores
 */
#include <stdio.h>            /* standard input/output - enables printf()                              */
#include <stdlib.h>           /* standard library - enables exit()                                     */
#include <unistd.h>           /* Unix standard library - enables usleep() and pid_t                    */
#include <signal.h>           /* enables sigaction(), sigemptyset(), and constants like SIGUSR1        */
#include <sys/mman.h>         /* shared memory access - enables mmap() and munmap()                    */
#include <sys/stat.h>         /* permission mode constants that shm_open() relies on                   */
#include <sys/wait.h>         /* provides waitpid() allows me to wait for child processes to finish    */
#include <sys/types.h>        /* provides pid_t which is needed for storing PIDs from fork ()          */
#include <fcntl.h>            /* provides O_RDWR flag used in shm_open() for read/write access         */
#include <semaphore.h>        /* provides sem_t, sem_open(), sem_wait(),sem_post(), and sem_close()    */
#include "dungeon_info.h"     /* our dep - Dungeon struct definition and shared memory/semaphore names */
#include "dungeon_settings.h" /* our dep - constants like DUNGEON_SIGNAL, SEMAPHORE_SIGNAL, timings    */

int main (){
  /* Create shared memory if not already created. Enable Read and Write */

  int shm_fd = shm_open(dungeon_shm_name, O_CREAT | O_RDWR, 0666); 
  if (shm_fd == -1) {
      perror("[Game] shm_open failed")
      exit(1);
  }

  /* ftruncate sets the size of shared memory to fit Dungeon Struct */
  /* by default its size is 0 which will fail mmap */
  if (ftruncate(shm_fd, sizeof(struct Dungeon))== -1 {
      perror("[Game] ftruncate failed");
      exit(1);
  }

  /* mmap maps shared memory into this process which allows me to use it as a pointer */
  struct Dungeon *dungeon = mmap(
  
