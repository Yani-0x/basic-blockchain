# Basic Blockchain

I developed this project for educational purposes. It still has several vulnerabilities and weak parts in the code.

- Use two virtual machines or two physical machines on the same local network to test it.
- Both machines listen on the same port (2000), so running both instances on the same machine may cause a port conflict.

## How to run it on Linux

1. Clone the repository:

   git clone <repository-url>

2. Enter the project directory:

   cd basic-blockchain

3. Compile the source files:

   g++ blockchain.cpp -o blockchain -lsqlite3 -pthread

4. Run the program:

   ./blockchain

## Testing

- Make sure both machines or virtual machines are connected to the same local network.
- Run the program on both machines.
- Use option 1 to create a transaction.
- Use option 2 to broadcast the transaction.
- The other machine should receive and validate it.

**Note:** Make sure UDP port 2000 is allowed through your Linux firewall.

## Windows users

- This project uses Linux-specific commands and is not cross-platform.
- Make sure you test it on Linux, or modify the code to adapt it to your operating system.
