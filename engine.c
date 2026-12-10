/*
File: engine.c
Author: Blake Ackland
Project: MarketOrderMatching
Assignment: CPE2600 Lab 15
Section: 131
Description: Starts the exchange and replays orders from a text file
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

//Declare local functions
static int replay_orders(FILE *input, int socket_fd);

/*
Takes command line arg for file containing order info, then opens that
 file. A child process runs a order matching engine while a parent
 process replays orders and prints the child's replies. The two-way
 communication is possible because of socket pairing. When the file ends,
 the parent closes its socket and waits for the child to finish.
*/
int main(int argc, char *argv[])
{
    //Declare variables
    const char *input_path = NULL;
    int option, child_status;
    pid_t pid;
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

    //New IPC technique: socketpair()
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1)
    {
        perror("socketpair");
        fclose(input);
        exit(1);
    }

    pid = fork();

    //Child
    //Keeps sockets[1] and runs the matching engine
    if (pid == 0)
    {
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
    //Keeps sockets[0] and replays orders
    else if (pid > 0)
    {
        close(sockets[1]);
        int replay_result = replay_orders(input, sockets[0]);
        fclose(input);
        close(sockets[0]);

        if (waitpid(pid, &child_status, 0) == -1)
        {
            perror("waitpid");
            exit(1);
        }

        if (replay_result != 0 || child_status != 0)
        {
            exit(1);
        }
    }

    //Close sockets and input on error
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

/*
Reads one order at a time from input file (orders.txt) and sends it
 through the socket_fd. Waits for an prints one exchange reply before
 reading the next order. Returns 0 when file ends normally or -1 if
 there is an error reading the file.
*/
static int replay_orders(FILE *input, int socket_fd)
{
    //Declare variables
    char line[BUFLEN];
    char reply[BUFLEN];
    int result = 0;
    errno = 0;
    
    //get an order replay line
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