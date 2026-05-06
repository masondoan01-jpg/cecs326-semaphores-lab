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
  /* 1. Create shared memory if not already created. Enable Read and Write */
  int shm_fd = shm_open(dungeon_shm_name, O_CREAT | O_RDWR, 0666); 
  if (shm_fd == -1) {
      perror("[Game] shm_open failed");
      exit(1);
  }
  /* ftruncate sets the size of shared memory to fit Dungeon Struct */
  /* by default its size is 0 which will fail mmap */
  if (ftruncate(shm_fd, sizeof(struct Dungeon))== -1) {
      perror("[Game] ftruncate failed");
      exit(1);
  }
  /* mmap maps shared memory into this process which allows me to use it as a pointer */
  struct Dungeon *dungeon = mmap(NULL, sizeof(struct Dungeon), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
  if (dungeon == MAP_FAILED) {
      perror("[Game] mmap failed");
      exit(1);
  }
  printf("[Game] Shared Memory created Successfully.\n");

  /* 2. Create Semaphores (levers) for the treasure room */
  /* O_CREAT creates them fresh, initial value 1 means sem_wait won't block immediately - lever starts available */
  sem_t *lever_one = sem_open(dungeon_lever_one, O_CREAT, 0666, 1);
  if (lever_one == SEM_FAILED) {
      perror("[Game] sem_open lever_one failed");
      exit(1);
  }
  /* Semaphore (lever) two creation */
  sem_t *lever_two = sem_open(dungeon_lever_two, O_CREAT, 0666, 1);
  if (lever_two == SEM_FAILED) {
      perror("[Game] sem_open lever_two failed");
      exit(1);
  }

  printf("[Game] Semaphores created Successfully.\n");

  /* 3. Fork and exec the three character processes */
  /* fork() creates a copy of this process where exec() replaces it with the character executable in child process */
  /* parent records the childs' PID to pass to RunDungeon */
  pid_t barbarian_pid = fork();
  if (barbarian_pid == -1) {
      /* Fork failed so print error */
      perror("[Game] fork Barbarian failed");
      exit(1);
  }
  if (barbarian_pid == 0) {
      /* In the Child Process - replace with Barbarian */
      execl("./barbarian", "barbarian", NULL);
      perror ("[Game] execl Barbarian failed");
      exit(1);
  }
  printf("[Game] Launched Barbarian PID %d\n", barbarian_pid);

  pid_t wizard_pid = fork();
  if (wizard_pid == -1) {
      /* Fork failed so print error */
      perror("[Game] fork Wizard failed");
      exit(1);
  }
  if (wizard_pid == 0) {
      /* In the Child Process - replace with Wizard */
      execl("./wizard", "wizard", NULL);
      perror ("[Game] execl wizard failed");
      exit(1);
  }
  printf("[Game] Launched Wizard PID %d\n", wizard_pid);

  pid_t rogue_pid = fork();
  if (rogue_pid == -1) {
      /* Fork failed so print error */
      perror("[Game] fork rogue failed");
      exit(1);
  }
  if (rogue_pid == 0) {
      /* In the Child Process - replace with Rogue */
      execl("./rogue", "rogue", NULL);
      perror ("[Game] execl Rogue failed");
      exit(1);
  }
  printf("[Game] Launched Rogue PID %d\n", rogue_pid);

  /* 4. Briefly sleep to give the character processes enough time to start up    */
  /* connect to shared memory right before RunDungeon begins                  */
  sleep(1); /* one second is enough time for all three processes to intialize */

  /* 5. Start the Dungeon which begins to pass PIDs to all three character processes */
  /* The order is specific: Wizard, Rogue, Barbarian                                 */
  /* This call blocks until the entire dungeon is finished intializing               */
  RunDungeon(wizard_pid, rogue_pid, barbarian_pid);

  /* 6. waitpid() */
  waitpid(barbarian_pid, NULL, 0); /* Wait for Barbarian to finish */
  waitpid(wizard_pid, NULL, 0); /* Wait for Wizard to Finish       */
  waitpid(rogue_pid, NULL, 0); /* Wait for Rogue to finish         */

  /* 7. clean up and disconnect from all opened       */
  /* print first then close everything to avoid error */
  printf("[Game] Dungeon Cleared. Cleaning up and exiting.\n");
  sem_close(lever_one); /* disconnect from semaphore (lever) one  */
  sem_close(lever_two); /* disconnect from semaphore (lever) two  */
  munmap(dungeon, sizeof(struct Dungeon)); /* disconnect from shared memory  */
  close(shm_fd);  /* close the file descriptor  */
  shm_unlink(dungeon_shm_name);  /* delete shared memory from system */
  sem_unlink(dungeon_lever_one); /* delete lever one from system */
  sem_unlink(dungeon_lever_two); /* delete lever two from system */
   
   return 0; /* 0 means it returned successfully - no errors */
}
