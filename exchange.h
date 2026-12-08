/*
 * File: exchange.h
 * Author: Blake Ackland
 * Assignment: CPE2600 Lab 15
 * Section: 131
 * Description: Declares functions shared by the replay and exchange.
 */

#ifndef EXCHANGE_H
#define EXCHANGE_H

#include <stddef.h>

//Constants
#define BUFLEN 256

int run_exchange(int socket_fd);
int send_line(int socket_fd, const char *line);
int receive_line(int socket_fd, char *buffer, int capacity);

#endif