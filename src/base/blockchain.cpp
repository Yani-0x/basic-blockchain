
#include <iostream>
#include <ctime>
#include <limits>
#include <cstring>
#include <stdlib.h>
#include <unistd.h>
#include <thread>
#include <atomic>
#include <sqlite3.h>
#include<mutex>

#include "../headers/block.h"

#define DATA_SIZE 256
std::mutex print_menu_mtx;

std::atomic<bool> print_menu_visible(false);
std::atomic<bool> running(true);

void print_menu();
void block_info(block *block_core);
void create_block(transaction *transaction_core,block *ne_block);
std::string serializedTransaction(transaction *transaction_core);
std::string block_hashSerialized(block *ne_block);
void save_transaction_db(transaction *transaction_core);
void validate_transaction(transaction *transaction_core);
void fill_transaction(transaction *transaction_core){
    
    // The sender in our case is our ip addr
    // i use bash command to make it easy to extract our ip addr
    // put it inside a temp file and read from it.
    int status = system("hostname -I | awk '{print $1}' > my_ip.txt");
    if (status != 0){
        fprintf(stderr,"failed to curl the command");
        exit(0);
    }
    FILE * ip = fopen("my_ip.txt","r");
    if(ip == NULL){
        fprintf(stderr,"error opeing the file");
        exit(0);
    }
    // read it from the file to our structure field
    if(fgets(transaction_core->sender,
        sizeof(transaction_core->sender),ip)!= NULL){
           // printf("Read IP from file: %s\n", transaction_core->sender);
           printf("ip recorded \n");
        }
    //eliminate the \n 
    transaction_core->sender[strcspn(transaction_core->sender, "\n")] = '\0';
    fclose(ip);
    // we choose the destination ip addr manually
    std::cout<< "destination ip addr: ";
    std::cin >> transaction_core->destination;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cout << "data: ";
    std::cin.getline(transaction_core->data,DATA_SIZE);
    std::cout<<"[] The  transaction saved | no errors detected "<<'\n';
    //hashing data using sha256 with bash. so lazy to use another method

    // we need to hash our data so we create a file to put inside the data.
    FILE *temp = fopen("hash_temp.txt","w+");
    if(temp == NULL){
        fprintf(stderr,"error opening the file");
        return;
    }
    // data copying.
    transaction_core->timestamp = time(NULL);
    // the hash of a transaction in our case is the ==> sha256(fieldx|fieldy|fieldz...)
    std::string serializedRep = serializedTransaction(transaction_core);
    std::cout << serializedRep<<'\n';
    for (int i=0;i<serializedRep.length();i++){
        if(serializedRep[i] == '\0') break;
        fprintf(temp,"%c",serializedRep[i]);
    }
    fclose(temp);
    // we hash the file content  and put it back to our file to read from it.
    status = system("sha256sum hash_temp.txt | awk '{print $1}' > hash.txt && mv hash.txt hash_temp.txt");

    if ((temp=fopen("hash_temp.txt","r")) == NULL){
        perror("error opening the hashed file");
        return;
    }

    fgets(transaction_core->hash,sizeof(transaction_core->hash),temp);
    transaction_core->hash[strcspn(transaction_core->hash, "\n")] = '\0';
    fclose(temp);

    // we record the transaction time
    
}


std::string serializedTransaction(transaction *transaction_core)
{
    std::string serialRep;
    serialRep += std::to_string(transaction_core->id)
    +'|'+std::to_string(transaction_core->timestamp)+'|'
    +transaction_core->data+'|';

    for(int i = 0; transaction_core->sender[i]!='\0';i++)
    {
        serialRep += transaction_core->sender[i];
    }
    serialRep += '|';
    for (int i = 0;transaction_core->destination[i]!='\0';i++){
        serialRep += transaction_core->destination[i];
    }

    
    return serialRep;
}

void transaction_info(transaction *transaction_core){
      if(transaction_core == NULL)
      {
        fprintf(stderr,"trying to show transaction while it is empty?\n fill it first\n\n");
        return;
      }
      std::cout << "-------------------------TRANSACTION-----------------------------------------\n";
      std::cout << transaction_core->data <<"\n";
            std::cout << "Transaction Sender: " <<transaction_core->sender<<"\n";
            std::cout << "Transaction Destination: "<<transaction_core->destination<<"\n";
            std::cout << "T Timestamp: "<<ctime(&transaction_core->timestamp);// has \n by default;
            std::cout << "Transaction's Hash: "<<transaction_core->hash<<"\n";
      std::cout << "-------------------------EOF TRANSACTION-----------------------------------------\n";
};
//std::cout<< "to view blocks history input : 2"<<"\n";
        //std::cout<< "Print the transaction infos. If not empty enter : 3 "<<"\n";
        //case 3:  transaction_info(&transaction_core); break;






void behave_as_server()
{
    struct sockaddr_in server,client;
    int udp_socket;
    //int n;
    //int confd;

    // create a udp socket because we need to receive braodcast
    udp_socket = socket(AF_INET,SOCK_DGRAM,0);
    // configure the server to listen to port 2000
    server.sin_family = AF_INET;
    server.sin_port = htons(2000);
    server.sin_addr.s_addr = htonl(INADDR_ANY); //listen to all broadcasts from local network
    // we bind the udp socket to the server struct.
    bind(udp_socket,(struct sockaddr *)&server,sizeof(server));

    // while the server running in the background
    while(running){
        transaction transaction_recv = {};
        socklen_t client_len = sizeof(client);
        // put the content we recived into transaction_recv
        int bytes = recvfrom(udp_socket, &transaction_recv, sizeof(transaction_recv) - 1, 0,
                            (struct sockaddr *)&client, &client_len);



        // print its details
        if (bytes > 0) {
            std::lock_guard<std::mutex> lock(print_menu_mtx);
            
            std::cout<< " \n[server]transaction received : \n";
            
            transaction_info(&transaction_recv);
            validate_transaction(&transaction_recv);
            
            print_menu();
            print_menu_visible = true;
        }
    }

    close(udp_socket);


}


void behave_as_client(transaction *transaction_core)
{
    struct sockaddr_in dest;
    int udp_socket;
    // create a udp socket
    udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    // initialize the dest fields to 0
    memset(&dest, 0, sizeof(dest));
    // configure the destination
    dest.sin_family = AF_INET;
    // the destination is listening to port 2000
    dest.sin_port = htons(2000);
    // why we tell the client to send to ip = 255.255.255.255?
    // because sending to this ip will broadcast  to every maachine in our local network.
    inet_pton(AF_INET, "255.255.255.255", &dest.sin_addr);
    /* u might ask why are we configuring the destination inside the client function?
    well it is because the client needs to know how the server is working and which port is listening to. */


    // we configure the socket to be able to broadcast
    int broadcast = 1;
    setsockopt(udp_socket, SOL_SOCKET, SO_BROADCAST, &broadcast, sizeof(broadcast));



    // we send our transaction
    sendto(udp_socket, transaction_core, sizeof(*transaction_core), 0,
           (struct sockaddr *)&dest, sizeof(dest));

    printf("\n[client] Broadcast sent\n");
    close(udp_socket);

}


void validate_transaction(transaction *transaction_core ){
    /*we calculate the hash of the transaction that
     we received and compare it to its hash. If they are equal we validate it by saving it in our database if they arent
     we do nothing (we are trying to make the code as simple as possible)
    */
    std::string hash_clacule;
    if (    transaction_core->data[0] == '\0' ||
            transaction_core->destination[0] == '\0' ||
            transaction_core->sender[0] == '\0' ||
            transaction_core->hash[0] == '\0' ||
            transaction_core->timestamp == 0){
        printf("transaction is invalid && a field or more are missing");
        return;
    }else{
        std::string serializedRep = serializedTransaction(transaction_core);
        // we calculate the hash  and compare it to transaction_core->hash;
        FILE *temp = fopen("hash_calcule.txt","w+");
        if(temp == NULL){
            perror(" [x]Error occured when opening file in validate_transaction ");
            return;
        }
        for (int i=0;i<serializedRep.length();i++){
            if(serializedRep[i] == '\0') break;
            fprintf(temp,"%c",serializedRep[i]);
        }
        fclose(temp);
        int status = system("sha256sum hash_calcule.txt | awk '{print $1}' > hash_c.txt && mv hash_c.txt hash_calcule.txt");
        temp = fopen("hash_calcule.txt","r");
        fseek(temp,0,SEEK_END);
        // we point to the end of the file so we can get its size by ftell
        long  size_hash = ftell(temp);
        // we point to the start of file again
        fseek(temp,0,SEEK_SET);
        // we reserve a memory for the hash buffer based on the size of the hash
        char *buff_hash = (char *)malloc(size_hash+1);
        fgets(buff_hash,size_hash+1,temp);
        buff_hash[strcspn(buff_hash, "\n")] = '\0';
        fclose(temp);
         // we compare the two hashes
        if (strcmp(buff_hash, transaction_core->hash) != 0) {
            printf("check stderr for more info \n");
            perror("hashes arent equal | high chance the data have been altered in the way\n");
            
            free(buff_hash);
            return;
        }
       
    
        //printf("[/]transaction is valid hashes are equal fields arent missing ready to save it ?\n");
        //printf("existed hash: %s\n",transaction_core->hash);
        //printf("calculated hash:%s\n",buff_hash);
        free(buff_hash);
        // we save the transaction in a database sqlite3.
        save_transaction_db(transaction_core);
    }
}

void save_transaction_db(transaction *transaction_core){
    sqlite3 *db_mnpltr = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;
    rc = sqlite3_open("transaction.db",&db_mnpltr);
    if(rc != SQLITE_OK){
        perror(" Erreur opening the db");
        sqlite3_close(db_mnpltr);
        return;
    }
    const char *sql_create = "create table if not exists transactions("
    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
    "sender TEXT NOT NULL,"
    "destination TEXT NOT NULL,"
    "data TEXT NOT NULL,"
    "hash TEXT NOT NULL,"
    "timestamp NUMBER NOT NULL);";
    rc = sqlite3_exec(db_mnpltr,sql_create,NULL,NULL,NULL);
    if(rc != SQLITE_OK){
        perror(" Erreur creating the db ");
        sqlite3_close(db_mnpltr);
        return;
    }
    const char *sql_insert = "insert into transactions (id,sender,destination,data,hash,timestamp) values(?,?,?,?,?,?)";
    sqlite3_prepare_v2(db_mnpltr,sql_insert,-1,&stmt,NULL);
    //sqlite3_bind_int(stmt,1,transaction_core->id);
    sqlite3_bind_text(stmt,2,transaction_core->sender,-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt,3,transaction_core->destination,-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt,4,transaction_core->data,-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt,5,transaction_core->hash,-1,SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt,6,transaction_core->timestamp);
    if(sqlite3_step(stmt) != SQLITE_DONE){
        fprintf(stderr, "Insert error: %s\n", sqlite3_errmsg(db_mnpltr));
        sqlite3_finalize(stmt);
        sqlite3_close(db_mnpltr);
        return;
    }else{
        printf("[/]transaction saved .\n");
        block *ne_block = (block *)malloc(sizeof(block));
        create_block(transaction_core,ne_block);
        free(ne_block);
        fflush(stdin);
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db_mnpltr);
}



void create_block(transaction *transaction_core,block *ne_block){
    FILE *f = fopen("blocks.txt","r");
    if(f==NULL){
        f = fopen("blocks.txt","w+");
        fclose(f);
        f = fopen("blocks.txt","r");
        if(f==NULL){
            perror("error reading the file \n");
            return;
        }
    }
    fseek(f,0,SEEK_END);
    size_t size = ftell(f);
    fseek(f,0,SEEK_SET);
    // if there is no block create the first block (the genesis block) and give it a hash + a previous hash='0'
    if(size == 0){ 
        ne_block->id = 0;
        memcpy(&ne_block->Transaction,transaction_core,sizeof(transaction));
        strcpy(ne_block->previousHash,"0");
        ne_block->timestamp = time(NULL);

        std::string serializedB = block_hashSerialized(ne_block);
        int serial_length = serializedB.length();
        char buff_serial_rep_container[serial_length+1];
        for(int i=0;i<serial_length;i++){
            buff_serial_rep_container[i] = serializedB[i];
        }
        buff_serial_rep_container[serial_length] = '\0';
        FILE *hash_the_serial_rep = fopen("hash_the_serial_rep.txt","wb");
        fwrite(&buff_serial_rep_container,serial_length+1,1,hash_the_serial_rep);
        fclose(hash_the_serial_rep);
        int status = system("sha256sum hash_the_serial_rep.txt |  awk '{print $1}' > hash_hash.txt && mv hash_hash.txt hash_the_serial_rep.txt");
        if(status != 0){
            perror("[x]system command ERROR \n");
            return;
        }
        FILE *hash_file = fopen("hash_the_serial_rep.txt","r");
        fseek(hash_file,0,SEEK_END);
        size_t size_hash = ftell(hash_file);
        fseek(hash_file,0,SEEK_SET);
        char *buff_hash = (char *)malloc(size_hash+1);
        fread(buff_hash,size_hash,1,hash_file);
        buff_hash[size_hash] = '\0';
        buff_hash[strcspn(buff_hash, "\n")] = '\0';
        fclose(hash_file);
        memcpy(ne_block->hash,buff_hash,size_hash+1);
        fclose(f);
        f = fopen("blocks.txt","rb+");
        fwrite(ne_block,sizeof(block),1,f);
        fclose(f);
        free(buff_hash);
        block_info(ne_block);
        //std::cout <<"block_info executed i think everything works fine \n" << std::flush;
        
    }else {
       
        fseek(f, -static_cast<long>(sizeof(block)), SEEK_END); // point the ptr to the end of the file;
        block temp_block_holder;// holds the previous block temporarily;
        // read the previous block to the temporar struct
        fread(&temp_block_holder,sizeof(block),1,f);
        ne_block->id = temp_block_holder.id + 1;
        // copy the transaction into the block
        memcpy(&ne_block->Transaction,transaction_core,sizeof(transaction));
        strcpy(ne_block->previousHash,temp_block_holder.hash);
        ne_block->timestamp = time(NULL);
        std::string serializedB = block_hashSerialized(ne_block);
        int serial_length = serializedB.length();
        char buff_serial_rep_container[serial_length+1];
        for(int i=0;i<serial_length;i++){
            buff_serial_rep_container[i] = serializedB[i];
        }
        buff_serial_rep_container[serial_length] = '\0';
        FILE *hash_the_serial_rep = fopen("hash_the_serial_rep.txt","wb");
        fwrite(&buff_serial_rep_container,serial_length+1,1,hash_the_serial_rep);
        fclose(hash_the_serial_rep);
        int status = system("sha256sum hash_the_serial_rep.txt |  awk '{print $1}' > hash_hash.txt && mv hash_hash.txt hash_the_serial_rep.txt");
        if(status != 0){
            perror("[x]system command ERROR \n");
            return;
        }
        FILE *hash_file = fopen("hash_the_serial_rep.txt","r");
        fseek(hash_file,0,SEEK_END);
        size_t size_hash = ftell(hash_file);
        fseek(hash_file,0,SEEK_SET);
        char *buff_hash = (char *)malloc(size_hash+1);
        fread(buff_hash,size_hash,1,hash_file);
        buff_hash[size_hash] = '\0';
        buff_hash[strcspn(buff_hash, "\n")] = '\0';
        fclose(f);
        fclose(hash_file);
        f = fopen("blocks.txt","rb+");
        fseek(f,0,SEEK_END);
        memcpy(ne_block->hash,buff_hash,size_hash+1);
        fwrite(ne_block,sizeof(block),1,f);
        fclose(f);
        free(buff_hash);
        block_info(ne_block);
        std::cout << "block_info executed i think everything works fine \n"<< std::flush;
        

        
    }
}


void block_info(block *block_core){
      if(block_core == NULL)
      {
        fprintf(stderr,"trying to show transaction while it is empty?\n fill it first\n\n");
        return;
      }
            std::cout << "---------------------------BLOCK---------------------------------------\n";

            std::cout <<"[info]Block ID: " << block_core->id <<"\n";
            transaction_info(&block_core->Transaction);
            std::cout << "[info]BlockHash: " << block_core->hash<<"\n";
            std::cout << "[info]Previous Hash: " << block_core->previousHash <<"\n";
            std::cout << "[info]Block Timestamp: " << ctime(&block_core->timestamp);

            std::cout << "---------------------------END BLOCK---------------------------------------\n" << std::flush;

};

std::string block_hashSerialized(block *ne_block){
    std::string serializedBlock;
    serializedBlock += std::to_string(ne_block->id)+'|';
    serializedBlock += serializedTransaction(&ne_block->Transaction);
    serializedBlock += '|';
    serializedBlock += ne_block->previousHash;
    serializedBlock += '|';
    serializedBlock += std::to_string(ne_block->timestamp);
    

    return serializedBlock;
}

void print_menu(){
        std::cout <<"------------------------------------------------\n";
        std::cout <<"[--] options :"<<'\n';
        std::cout<< "[x] To start a transaction enter : 1 "<<"\n";
        std::cout<< "[x] Broadcast the transaction enter 2" << '\n';
        std::cout<<" [x] Show transaction details enter 3" << '\n';
        std::cout<< "[x] You can exit with : 0"<<"\n";
        std::cout << " user input > " << std::flush;
}
int main(void)
{
    transaction transaction_core = {};
    int input;
    /* we run the server in the background so it does not block our main thread  */
    std::thread server_thread(behave_as_server);
    while(true){
        {
            
            std::lock_guard<std::mutex> lock(print_menu_mtx);
            if(print_menu_visible != true){
                
                print_menu();
                
            }else{
                print_menu_visible = false;
            }
            // the mutex will unlock the block and everything inside can be used by another thread.
        }
        std::cin >> input;

        

        switch(input){
            case 0:
                    running = false; 
                    server_thread.join();  
                    exit(0);
                    break;
            case 1:  fill_transaction(&transaction_core); break;
            case 2:  behave_as_client(&transaction_core); break;
            case 3:  transaction_info(&transaction_core); break;
            default: std::cout << " not a valid option try again"; break;


        }
           

           
        
        
    }
 








    return 0;
}
