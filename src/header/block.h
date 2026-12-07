#ifndef BLOCK_H
#define BLOCK_H

#include "transaction.h"

typedef struct {
    int id;
    transaction Transaction;
    char hash[256];
    char previousHash[256];
    time_t timestamp;

}block;

/*typedef struct {
    block ne_block;
    blockchain *next;
    blockchain *perv;

}blockchain;*/
block block_core;


#endif