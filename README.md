Project Overview

Introduction:
This project implements a Connect Four Game as a Linux Kernel Module. The module creates a character device /dev/fourinarow that allows users to play the game by running commands and reading responses. The game features an 8x8 board and supports a human player vs a computer player with random moves. The game also includes win and tie detection.

Contact:
Jackson Bowler
AG79173
jbowler1@umbc.edu

Installation and Setup:
Linux kernel headers & GCC

The kernel module compiles with: make
Load the module with: sudo insmod fourinarow.ko
Interact with the game using the device file with: 
write: echo "COMMAND" >> /dev/fourinarow
read: cat /dev/fourinarow

Remove the module with: sudo rmmod fourinarow

Testing Strategy:
Although no test file was required for this project, all commands were thoroughly tested.
- Tested RESET command for each color
- Tested BOARD command to display the board
- Tested DROPC command for player turn
- Tested CTURN command for computer turn
- Tested winning, losing, and tying games
- Tested incorrect colors, columns, turns, and other commands

Troubleshooting:
Once I understood init and exit, the project went smoothly.
Initially ran into issues upon exit
Ran into multiple git corruption issues, solved by creating a local copy 
of my code then restoring to previous commit.

References:
Used most of the references listed in the project document, especially The Linux Kernel API and lkmpg.
Videos on the google drive were very helpful, thanks!
https://archive.kernel.org/oldlinux/htmldocs/kernel-api/
https://linux.die.net/lkmpg/index.html