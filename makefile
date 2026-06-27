CC = g++ -std=c++20 -O3 -Wall -Wextra -o

default: example
all: example perform
example:
	$(CC) ufp ufp_example.cpp
perform:
	$(CC) perf ufp_performance.cpp
clean:
	rm ufp perf

.PHONY: example perform
