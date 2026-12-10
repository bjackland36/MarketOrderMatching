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
#define BUFLEN 256

//Functions
int run_exchange(int socket_fd);
int send_line(int socket_fd, const char *line);
int recv_line(int socket_fd, char *buffer, int capacity);

#endif