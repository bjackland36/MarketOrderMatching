/*
 * File: exchange.c
 * Author: Blake Ackland
 * Project: MarketOrderMatching
 * Assignment: CPE 2600 Lab 15
 * Section: 131
 * Description: Matches limit orders, logs order fills, and maintains the book.
 */
//Include Libraries
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "exchange.h"

//struct for info about each order
typedef struct order
{
    int id;
    int shares;
    double price;
    struct order *nextorder;
}

//Run the exchange until the replay process closes its socket
int run_exchange(int socket_fd)
{
    struct order *buys = NULL, *sells = NULL;
    char line[BUFLEN], reply[BUFLEN], action[8], extra;
    int next_id = 1, result = 0, status = 0, shares;
    double price;

    FILE *order_log = fopen("trades.txt", "w");
    if (order_log == NULL)
    {
        perror("fopen trades.txt");
        return -1;
    }

    while (result == 0 && (status = receive_line(socket_fd, line, sizeof(line))) == 1)
    {
        if (sscanf(line, "%7s %d %lf %c", action, &shares, &price, &extra) != 3 || (strcmp(side, "BUY") != 0 && strcmp(side, "SELL") != 0) || shares <= 0 || !(price > 0))
        {
            snprintf(reply, sizeof(reply), "ERROR: invalid order");
        }

        else
        {
            int is_buy = strcmp(action, "BUY") == 0;
            int id = next_id++;
            int remaining = shares;

            result = match_order(is_buy ? &sells : &buys, id, &remaining, price, is_buy, log);
            if (result == 0 && remaining > 0)
            {
                result = add_order(is_buy ? &buys : &sells, id, remaining, price, is_buy);
            }
            snprintf(reply, sizeof(reply), "ORDER #%d FILLED %d RESTING %d", id, shares - remaining, remaining);
        }

        if (result == 0 && send_line(socket_fd, reply) == -1)
        {
            perror("send reply");
            result = -1;
        }
    }

    if (status == -1)
    {
        perror("receive order");
        result = -1;
    }

    if (result == 0)
    {
        printf("BUY ORDERS:\n");
    }

        while (buys != NULL)
    {
        struct order *next = (*buys).next;
        if (result == 0)
        {
            printf("#%d %d @ %.2f\n", (*buys).id, (*buys).shares, (*buys).price);
        }
        free(buys);
        buys = next;
    }

    if (result == 0)
    {
        printf("SELL ORDERS:\n");
    }
    while (sells != NULL)
    {
        struct order *next = (*sells).next;
        if (result == 0)
        {
            printf("#%d %d @ %.2f\n", (*sells).id, (*sells).shares, (*sells).price);
        }
        free(sells);
        sells = next;
    }

    if (fclose(order_log) != 0)
    {
        perror("close trades.txt");
        result = -1;
    }
    return result;
}

//Send one newline-terminated message. Return 0 on success or -1 on error
int send_line(int socket_fd, const char *line)
{
    /*
    Set bytes_remaining to the length of line
Set position to the beginning of line

While bytes remain:
    Try to send the remaining bytes starting at position
    If interrupted by a signal (EINTR), retry
    If the send fails or makes no progress, return -1
    Advance position by the number of bytes actually sent
    Subtract that number from bytes_remaining

If line did not already end in '\n':
    Send one '\n', retrying on EINTR
    If that send fails or makes no progress, return -1

Return 0
    */
}

//Return 1 for a complete line, 0 for clean EOF, or -1 on error
int receive_line(int socket_fd, char *buffer, int capacity)
{
    /*
    If capacity is less than 1, return -1
Set length to 0

Repeat:
    Try to read one byte from the socket

    If interrupted by a signal (EINTR), retry
    If the read fails, return -1

    If the read returns zero bytes:
        If length is 0, return 0 for clean EOF
        Otherwise, return -1 for an unfinished line

    If the byte is '\n':
        Store '\0' at buffer[length]
        Return 1

    If length is already capacity - 1:
        Return -1 because the line is too long

    Store the byte at buffer[length]
    Increase length by 1
    */
}

static int add_order(struct order **book, int id, int shares, double price, int is_buy)
{

}

static int match_order(struct order **other, int id, int *shares, double price, int is_buy, FILE *log)
{

}
