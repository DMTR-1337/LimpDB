#ifndef SERVER_HPP
#define SERVER_HPP

#include <cstdint>
#include <string>
#include "../LimpDB/LimpDB.hpp"

/*Socket definitions*/
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
typedef int SOCKET;
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

class Server
{
private:
    SOCKET server_socket;
    uint16_t port;
    LimpDB& db;

    /*Handle connections in their own threads.*/
    void handle_client(SOCKET client_socket, std::string client_ip);

public:
    Server(uint16_t port, LimpDB& db);
    ~Server();

    void start();
};

#endif /*SERVER_HPP*/