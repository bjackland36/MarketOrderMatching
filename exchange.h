/*
 File: exchange.h
 Author: Blake Ackland
 Project: MarketOrderMatching
 Assignment: CPE2600 Lab 15
 Section: 131
 Description: Declares functions shared by the replay and exchange.
 */
//Include guard
#ifndef EXCHANGE_H
#define EXCHANGE_H

//Constants
#define BUFLEN 256 //Buffer length for both programs

//Functions

//Run the exchange until the replay process closes its socket
int run_exchange(int socket_fd);

//Send one message. Return 0 on success or -1 on error
int send_line(int socket_fd, const char *line);

//Return 1 for a complete line, 0 for end of file, or -1 on error
int recv_line(int socket_fd, char *buffer, int capacity);

#endif