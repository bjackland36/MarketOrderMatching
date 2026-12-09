/*
 * File: engine.c
 * Author: Blake Ackland
 * Project: MarketOrderMatching
 * Assignment: CPE2600 Lab 15
 * Section: 131
 * Description: Starts the exchange and replays orders from a text file.
 */
 //Include Libraries
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include "exchange.h"

//Declare static functions
static int replay_orders(FILE *input, int socket_fd);

int main(int argc, char *argv[])
{
    //Declare variables
    const char *input_path = NULL;
    int option, child_status;
    pid_t pid, waited;
    int sockets[2];

    //Get command-line arguments
    while ((option = getopt(argc, argv, "i:")) != -1)
    {
        switch (option)
        {
            case 'i':
                input_path = optarg;
                break;
            default:
                fprintf(stderr, "Usage: %s -i <orders.txt>\n", argv[0]);
                exit(1);
        }
    }

    //Return usage if no file given
    if (input_path == NULL)
    {
        fprintf(stderr, "Usage: %s -i <orders.txt>\n", argv[0]);
        exit(1);
    }

    FILE *input = fopen(input_path, "r");

    //Return error if file open fails
    if (input == NULL)
    {
        perror(input_path);
        exit(1);
    }

    //NEW IPC TECHNIQUE: socketpair()
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1)
    {
        perror("socketpair");
        fclose(input);
        exit(1);
    }

    pid = fork();

    //Child
    //
    if (pid == 0)
    {
        // Child keeps sockets[1] and runs the matching engine
        close(sockets[0]);
        fclose(input);

        int result = run_exchange(sockets[1]);

        close(sockets[1]);
        if (result != 0)
        {
            exit(1);
        }
    }

    //Parent
    //
    else if (pid > 0)
    {
        //Parent keeps sockets[0] and replays orders
        close(sockets[1]);
        int replay_result = replay_orders(input, sockets[0]);
        fclose(input);
        close(sockets[0]);  /* The child sees EOF after the last order. */

        waited = waitpid(pid, &child_status, 0);
        while (waited == -1 && errno == EINTR)
        {
            waited = waitpid(pid, &child_status, 0);
        }

        if (waited == -1)
        {
            perror("waitpid");
            exit(1);
        }

        if (replay_result != 0 || child_status != 0)
        {
            exit(1);
        }
    }

    else
    {
        perror("fork");
        close(sockets[0]);
        close(sockets[1]);
        fclose(input);
        exit(1);
    }

    return 0;
}

static int replay_orders(FILE *input, int socket_fd)
{
    char line[BUFLEN];
    char reply[BUFLEN];
    int result = 0;
    errno = 0;
    
    while (result == 0 && fgets(line, sizeof(line), input) != NULL)
    {
        if (strlen(line) == BUFLEN - 1 && line[BUFLEN - 2] != '\n')
        {
            fprintf(stderr, "Order line is too long\n");
            result = -1;
        }
        else if (send_line(socket_fd, line) == -1)
        {
            perror("send order");
            result = -1;
        }
        else
        {
            int received = recv_line(socket_fd, reply, sizeof(reply));

            if (received == 1)
            {
                printf("%s\n", reply);
                errno = 0; //Clear errno
            }
            else if (received == 0)
            {
                fprintf(stderr, "Socket closed before replying\n");
                result = -1;
            }
            else
            {
                perror("receive reply");
                result = -1;
            }
        }
    }

    if (result == 0 && errno != 0)
    {
        perror("read orders file");
        result = -1;
    }

    return result;
}