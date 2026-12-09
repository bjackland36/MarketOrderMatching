# Lab15_MarketOrderMatching
Author: Blake Ackland

Course: CPE2600 - 131

Instructor: Dr. Turney

Assignment: Lab 15 - Final Project

Last Update to README: 12/9/2026 by Blake Ackland

## Description of Program:

This project simulates a stock exchange for one stock. It reads buy and sell limit orders from a text file, matches them at the best available price within the order's limit, and gives earlier orders priority at the same price. The program has two processes:

* The parent reads the orders file, sends one order at a time, and prints the exchange's reply before sending the next order.
* The child assigns order numbers, matches orders, and keeps unfilled shares in the order book. It writes each fill to 'tradeLog.txt' and prints the remaining buy and sell orders after replay ends.

## Assignment Requirements:
* The program shall be POSIX-compliant
* The program shall be completed in GitHub
* The program shall include a .gitignore, Makefile, & README
* The program shall use the main branch for all commits
* The program shall comply with CPE2600 documentation standards
* The program shall build with no warnings
* The program shall be free of memory leaks
* The program shall incorporate a new IPC technique (socketpair();)
* The program shall read/write to files
* The program shall use dynamic memory

## Functional Requirements:
* Order replay: Read single-stock buy and sell limit orders from a file in arrival order.
* Validation: Reject malformed orders and quantities outside 1–10,000 shares. Assign accepted orders sequential IDs.
* Price-time priority: Match the best eligible price first, breaking ties by arrival order. Execute at the resting order's price.
* Partial fills: Match an incoming order against multiple resting orders as needed. Keep unfilled shares under the original order ID.
* Order status: Return one reply per submission with the order ID and immediate fill quantity, or a rejection message.
* Trade log: Record each fill's timestamp, buy and sell order IDs, quantity, and execution price.
* Final order book: Display outstanding buys from highest to lowest price and sells from lowest to highest, with arrival order preserved at each price.

## Build Instructions:

In Ubuntu, type 'make' in the project directory. To build without the Makefile, run 'gcc -Wall engine.c exchange.c -o matchingEngine'.

## Run Instructions:

Run the program from the project directory in one terminal.

'./matchingEngine -i orders.txt'

The program starts both processes and exits after it finishes the file. Open 'tradeLog.txt' to see the executed trades.

## 'orders.txt' File Format:

Each line contains the order type, number of shares, and limit price in dollars.

* 'BUY 6 101.00' requests 6 shares at $101.00 or less.
* 'SELL 3 100.00' offers 3 shares at $100.00 or more.

Each fill uses the price of the order already in the book. Any shares left over stay in the book under the original order number.

## Program Limitations:

* The program handles one stock and accepts 1 to 10,000 shares per order.
* The order book starts empty on each run. Each run overwrites 'tradeLog.txt'.
* Both processes run on the same machine and communicate over a socket pair.

### Example:

SELL 5 101.00
SELL 3 100.00
SELL 4 100.00
BUY 6 101.00
BUY 2 99.00

Order #4 fills 6 of 6 shares immediately. The trade log contains these two fills, shown here without timestamps:

BUYER #4    SELLER #2    3 shares @ $100.000
BUYER #4    SELLER #3    3 shares @ $100.000


The terminal prints one status line as each order is processed. Each line shows the timestamp, order ID, side, quantity, limit price, and how many shares filled immediately.

Tue Dec  8 22:44:52 2026 - Order #1: SELL 3 @ $100.000 - 0/3 shares filled immediately
Tue Dec  8 22:44:52 2026 - Order #2: BUY  5 @ $100.000 - 3/5 shares filled immediately
Tue Dec  8 22:44:52 2026 - Order #3: SELL 2 @ $99.000  - 2/2 shares filled immediately
Tue Dec  8 22:44:52 2026 - Order #4: SELL 4 @ $101.000 - 0/4 shares filled immediately

The terminal prints the final order book after the last order:

Unfilled BUY orders:
Order #5: 2 shares @ $99.000

Unfilled SELL orders:
Order #3: 1 shares @ $100.000
Order #1: 5 shares @ $101.000

