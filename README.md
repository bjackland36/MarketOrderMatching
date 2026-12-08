# MarketOrderMatching

## Requirements

- [ ] Build a POSIX C program that simulates buy and sell limit orders for one stock.
- [ ] Use 'getopt()' to accept an input file with `-i orders.txt`. Include a sample order file in the repository.
- [ ] Use 'fork()' to create two processes. The parent reads and sends orders, and the child runs the matching engine.
- [ ] Use 'socketpair()' as the new POSIX IPC technique. The parent sends each order and receives one reply over the same connection.
- [ ] Assign each valid order a sequential ID and store its price in integer cents. Reject invalid orders without changing the order book.
- [ ] Match orders at the best available price within the incoming order’s limit. At the same price, match the earliest order first.
- [ ] Support partial fills and allow one order to trade against multiple resting orders. Report how many shares filled and how many remain open.
- [ ] Store outstanding orders in dynamically allocated buy and sell lists. Free orders when fully filled and free remaining nodes on exit.
- [ ] Write each fill to 'trades.txt' with the buy and sell order IDs, share quantity, and execution price. Print the final order book after replay.
- [ ] Close the socket endpoints when finished and use 'waitpid()' to collect the child’s exit status.
- [ ] Include a 'Makefile' that builds without warnings and a '.gitignore' that excludes build files and generated logs. Verify that the program has no detectable memory leaks.
- [ ] Follow course source documentation standards and include my name, assignment, and section number.
- [ ] Document the project’s purpose, build and run commands, sample input, and expected output in 'README.md'.
- [ ] Keep all work on 'main' in the Lab 15 GitHub repository and add 'turney@msoe.edu' as a collaborator.
- [ ] Push the completed work and submission tag, post the repository URL in the Lab 15 Canvas comment, and demonstrate the program during Week 15.