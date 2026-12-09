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

    while (result == 0 && (status = recv_line(socket_fd, line, sizeof(line))) == 1)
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
    int length = strlen(line);
    int bytes_remaining = length;
    const char *position = line;

    while (bytes_remaining > 0)
    {
        int sent = sendto(socket_fd, position, bytes_remaining, MSG_NOSIGNAL, NULL, 0);

        if (sent == -1 && errno == EINTR)
        {
            continue;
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
        int sent = sendto(socket_fd, "\n", 1, MSG_NOSIGNAL, NULL, 0);
        while (sent == -1 && errno == EINTR)
        {
            sent = sendto(socket_fd, "\n", 1, MSG_NOSIGNAL, NULL, 0);
        }

        if (sent < 1)
        {
            return -1;
        }
    }

    return 0;
}

//Return 1 for a complete line, 0 for clean EOF, or -1 on error
int recv_line(int socket_fd, char *buffer, int capacity)
{
    if (capacity < 1)
    {
        return -1;
    }

    int length = 0;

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

static int add_order(struct book *book, int id, int shares, double price, int is_buy)
{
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

    while (current != NULL && ((is_buy && (*current).price >= price) || (!is_buy && (*current).price <= price)))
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

static int match_order(struct book *book, int id, int *shares, double price, int is_buy, FILE *order_log)
{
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

        time_t current_time = time(NULL);
        if (fprintf(order_log, "%.8s:  BUYER #%d\tSELLER #%d\t%d shares @ $%.3f\n", ctime(&current_time) + 11, buy_id, sell_id, fill, (*best).price) < 0)
        {
            perror("write trades.txt");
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