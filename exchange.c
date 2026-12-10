/*
File: exchange.c
Author: Blake Ackland
Project: MarketOrderMatching
Assignment: CPE 2600 Lab 15
Section: 131
Description: Matches limit orders, logs order fills, and maintains the order book
 */
//Include Libraries
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <errno.h>
#include <time.h>

#include "exchange.h"

//define constants
#define MAX_SHARES 10000 //Maximum amount of shares allowed per order
#define order_log_fd "tradeLog.txt"

//One resting order in the book
struct order
{
    int id; //Order number, assigned in arrival order
    int shares; //Shares still unfilled
    double price; //Limit price
    struct order *next; //Next order in linkedlist
};

//Order book to hold sell and buy orders in memory
struct book
{
    struct order *buys; //Buy orders
    struct order *sells; //Sell orders
};

//declare helper functions
static int match_order(struct book *book, int id, int *shares, double price, int is_buy, FILE *order_log);
static int add_order(struct book *book, int id, int shares, double price, int is_buy);

//Run the exchange until the replay process closes its socket
int run_exchange(int socket_fd)
{
    //Declare local variables
    struct book book = {NULL, NULL};
    char line[BUFLEN], reply[BUFLEN];
    int next_id = 1, result = 0, status = 0, shares;
    double price;

    //Open the trade log and write the session date at the top
    FILE *order_log = fopen(order_log_fd, "w");
    if (order_log == NULL)
    {
        perror("fopen trades.txt");
        return -1;
    }

    time_t now = time(NULL);
    fprintf(order_log, "Session Summary: %.7s %d %.4s\n", ctime(&now), (*localtime(&now)).tm_mday, ctime(&now) + 20);

    //Read orders until the parent closes the socket
    while (result == 0 && (status = recv_line(socket_fd, line, sizeof(line))) == 1)
    {
        //Split the line into: BUY/SELL, shares, price
        char *action = strtok(line, " \t\r\n");
        char *shares_str = strtok(NULL, " \t\r\n");
        char *price_str = strtok(NULL, " \t\r\n");
        char *extra = strtok(NULL, " \t\r\n");
        int valid = 0, is_buy = 0;

        //Ensure proper formatting and convert strings to proper datatype
        if (price_str != NULL && extra == NULL)
        {
            char *shares_end, *price_end;
            long count = strtol(shares_str, &shares_end, 10);
            price = strtod(price_str, &price_end);
            is_buy = strcmp(action, "BUY") == 0;

            valid = (is_buy || strcmp(action, "SELL") == 0) && *shares_end == '\0' && count > 0 && count <= MAX_SHARES && *price_end == '\0' && price > 0;
            if (valid)
            {
                shares = count;
            }
        }

        //Reject anything that isn't BUY/SELL, a whole number of shares, and a positive price
        if (!valid)
        {
            snprintf(reply, sizeof(reply), "ERROR: invalid order");
        }

        //Match against the book, then rest any unfilled shares
        else
        {
            int id = next_id++;
            int remaining = shares;

            time_t current_time = time(NULL);
            result = match_order(&book, id, &remaining, price, is_buy, order_log);
            if (result == 0 && remaining > 0)
            {
                result = add_order(&book, id, remaining, price, is_buy);
            }
            snprintf(reply, sizeof(reply), "%.24s - Order #%d: %-4s %d @ $%-7.3f - %d/%d shares filled immediately", ctime(&current_time), id, action, shares, price, shares - remaining, shares);
        }

        //Send the reply back to the parent
        if (result == 0 && send_line(socket_fd, reply) == -1)
        {
            perror("send reply");
            result = -1;
        }
    }

    //Print and free the orders that never matched
    struct order *buys = book.buys, *sells = book.sells;
    if (status == -1)
    {
        perror("receive order");
        result = -1;
    }

    if (result == 0)
    {
        printf("\nUnfilled BUY orders:\n");
    }

        while (buys != NULL)
    {
        struct order *next = (*buys).next;
        if (result == 0)
        {
            printf("Order #%d: %d shares @ $%.3f\n", (*buys).id, (*buys).shares, (*buys).price);
        }
        free(buys);
        buys = next;
    }

    if (result == 0)
    {
        printf("\nUnfilled SELL orders:\n");
    }
    while (sells != NULL)
    {
        struct order *next = (*sells).next;
        if (result == 0)
        {
            printf("Order #%d: %d shares @ $%.3f\n", (*sells).id, (*sells).shares, (*sells).price);
        }
        free(sells);
        sells = next;
    }

    //close order log
    if (fclose(order_log) != 0)
    {
        perror("close trades.txt");
        result = -1;
    }
    return result;
}

//Send a message, adding a newline if missing
int send_line(int socket_fd, const char *line)
{
    //Declare variables
    int length = strlen(line);
    int bytes_remaining = length;
    const char *position = line;

    //send may only send part of the data, so keep sending until nothing remains
    while (bytes_remaining > 0)
    {
        int sent = sendto(socket_fd, position, bytes_remaining, 0, NULL, 0);
        while (sent == -1 && errno == EINTR)
        {
            sent = sendto(socket_fd, position, bytes_remaining, 0, NULL, 0);
        }

        if (sent < 1)
        {
            return -1;
        }

        position += sent;
        bytes_remaining -= sent;
    }

    //Add a newline if the line didn't end with one
    if (length == 0 || line[length - 1] != '\n')
    {
        int sent = sendto(socket_fd, "\n", 1, 0, NULL, 0);
        while (sent == -1 && errno == EINTR)
        {
            sent = sendto(socket_fd, "\n", 1, 0, NULL, 0);
        }

        if (sent < 1)
        {
            return -1;
        }
    }

    return 0;
}

//Read one line, one byte at a time so it never consumes part of the next line
int recv_line(int socket_fd, char *buffer, int capacity)
{
    if (capacity < 1)
    {
        return -1;
    }

    int length = 0;

    //Loop until line is received
    while (1)
    {
        char c;
        int received = recvfrom(socket_fd, &c, 1, 0, NULL, NULL);

        if (received == -1)
        {
            return -1;
        }

        if (received == 0)
        {
            if (length == 0)
            {
                return 0;
            }
            return -1;
        }

        if (c == '\n')
        {
            buffer[length] = '\0';
            return 1;
        }

        if (length == capacity - 1)
        {
            return -1;
        }

        buffer[length] = c;
        length++;
    }
}

//Insert order into sorted list, skip past orders with equal or better price so the new order goes after them
static int add_order(struct book *book, int id, int shares, double price, int is_buy)
{
    //Allocate node to linkedlist in memory
    struct order *node = malloc(sizeof(*node));
    if (node == NULL)
    {
        perror("malloc");
        return -1;
    }
    (*node).id = id;
    (*node).shares = shares;
    (*node).price = price;

    struct order *prev = NULL, *current = (*book).sells;
    if (is_buy)
    {
        current = (*book).buys;
    }

    while (current != NULL && ((is_buy && (*current).price >= price)
            || (!is_buy && (*current).price <= price)))
    {
        prev = current;
        current = (*current).next;
    }
    (*node).next = current;

    if (prev != NULL)
    {
        (*prev).next = node;
    }
    else if (is_buy)
    {
        (*book).buys = node;
    }
    else
    {
        (*book).sells = node;
    }
    return 0;
}

//Fill new order against best resting orders on the opposite side
static int match_order(struct book *book, int id, int *shares, double price,
                        int is_buy, FILE *order_log)
{
    //Look through linkedlist if linkedlist is not empty
    while (*shares > 0)
    {
        struct order *best = (*book).buys;
        if (is_buy)
        {
            best = (*book).sells;
        }

        if (best == NULL || (is_buy && (*best).price > price) || (!is_buy && (*best).price < price))
        {
            return 0;
        }

        int fill = *shares;
        int buy_id = (*best).id, sell_id = id;
        if ((*best).shares < fill)
        {
            fill = (*best).shares;
        }
        if (is_buy)
        {
            buy_id = id;
            sell_id = (*best).id;
        }

        struct timespec now;
        clock_gettime(CLOCK_REALTIME, &now);
        if (fprintf(order_log, "%.8s.%4ld:  BUYER #%d\tSELLER #%d\t%d shares @ $%.3f\n",
            ctime(&now.tv_sec) + 11, now.tv_nsec, buy_id, sell_id, fill, (*best).price) < 0)
        {
            perror("write tradeLog.txt");
            return -1;
        }

        *shares -= fill;
        (*best).shares -= fill;

        if ((*best).shares == 0)
        {
            if (is_buy)
            {
                (*book).sells = (*best).next;
            }
            else
            {
                (*book).buys = (*best).next;
            }
            free(best);
        }
    }
    return 0;
}