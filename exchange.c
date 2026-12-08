/*
 * File: exchange.c
 * Author: Blake Ackland
 * Assignment: CPE 2600 Lab 15
 * Section: <your section>
 * Description: Matches limit orders, logs fills, and maintains the book.
 */

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "exchange.h"

//Run the exchange until the replay process closes its socket
int run_exchange(int socket_fd)
{

}

//Send one newline-terminated message. Return 0 on success or -1 on error
int send_line(int socket_fd, const char *line)
{
    
}

//Return 1 for a complete line, 0 for clean EOF, or -1 on error
int receive_line(int socket_fd, char *buffer, size_t capacity)
{
    
}