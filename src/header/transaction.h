#ifndef HELL_H
#define HELL_H
#include <time.h>
#include <string>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>

typedef struct {
    int id;
    char sender[50];
    char destination[50];
    char data[256];
    time_t timestamp;
    char hash[256];
    
}transaction;

//transaction *transaction_core = NULL;


















#endif




