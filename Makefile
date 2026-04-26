# =============================================================================
# Makefile for CECS 326 - Dungeon Lab
# =============================================================================
# A Makefile is made up of "rules" that follow this pattern:
#
#   target: dependencies
#   [TAB] command
#
# "target"       - the file you want to build (or a label like 'clean')
# "dependencies" - files that must exist/be up-to-date before running command
# "command"      - the shell command to produce the target
#                  !! Must be indented with a real TAB, not spaces for linux compatibility !!
# =============================================================================

# -----------------------------------------------------------------------------
# VARIABLES
# -----------------------------------------------------------------------------
# The purpose of using variables within our makefile allows for a modular updates to our code
# so I can make updates to change compiler/flags within one place

# CC = the compiler I am using
CC   =   gcc

# CFLAGS = compiler checks/flags every step of compilation 
#  -Wall    :  enables all common warnings which is great for catchin early bugs 
#  -Wextra  :  enables additional warnings beyond -Wall
#  -g       :  enables symbols for debugging (gbd access)
CFLAGS  =  -Wall -Wextra -g

# 
