#include "Server.hpp"
#include <cstdio>
#include <sstream>
#include <thread>
#include <vector>
#include <cstring>

/*Posix headers if not windows*/
#ifndef _WIN32
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#define closesocket close /*Windows closesocket to Linux close*/
#endif
#pragma comment(lib, "ws2_32.lib")

/*Constructor setup's the raw tcp socket*/
Server::Server(uint16_t port, LimpDB& db) : port(port), db(db)
{
#ifdef _WIN32
    /*Initialize Winsocks on Windows*/
    WSADATA wsaData;

    /*Request Winsock version 2.2*/
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        printf("WSAStartup failed.\n");
        exit(EXIT_FAILURE);
    }

#endif
    /*Create raw tcp socket*/
    /*AF_INET for IPv4, SOCK_STREAM for TCP*/
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET)
    {
        printf("Error creating socket.\n");
        exit(EXIT_FAILURE);
    }

    /*Allow address reuse*/
    /*This prevents "Address already in use" errors if you restart the server quickly*/
    int opt = 1;
#ifdef _WIN32
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    /*Bind socket to port*/
    /*Configure the server address structure*/
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY; /*Listen to all network interface's*/

    /*Attempt to bind the socket to the network interface and port*/
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR)
    {
        printf("Bind failed.\n");
        exit(EXIT_FAILURE);
    }

    /*Listen for incoming connections*/
    if (listen(server_socket, 10) == SOCKET_ERROR)
    { /*Up to 10 connections in the waiting queue*/
        printf("Listen failed.\n");
        exit(EXIT_FAILURE);
    }
}

/*Destructor to clean up sockets*/
Server::~Server()
{
    /*Close the main server socket if it is active*/
    if (server_socket != INVALID_SOCKET)
    {
        closesocket(server_socket);
    }
#ifdef _WIN32
    /*Clean up Windows socket library resources*/
    WSACleanup();
#endif
}

/*Handle client (private func)*/
void Server::handle_client(SOCKET client_socket, std::string client_ip)
{
    char buffer[1024]; /*Temporary buffer for incoming network data*/
    std::string client_buffer = ""; /*Holds keystrokes from client*/

    /*Infinite loop to keep the connection alive until the client drops*/
    while (true)
    {
        /*Clear the temporary buffer completely before reading*/
        memset(buffer, 0, sizeof(buffer));

        /*Read bytes from client*/
        int bytes_read = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

        /*If bytes_read is 0, the client closed the connection, if under 0 then a error has occured*/
        if (bytes_read <= 0)
        {
            printf("[DISCONNECT] Client %s disconnected.\n", client_ip.c_str());
            break; /*If packet empty or failed otherwise then disconnect.*/
        }

        /*Append the received bytes to our buffer*/
        client_buffer.append(buffer, bytes_read);

        /*Keep processing untill \n*/
        size_t pos;
        while ((pos = client_buffer.find('\n')) != std::string::npos)
        {

            /*Get everything up to the newline*/
            std::string raw_request = client_buffer.substr(0, pos);

            /*Remove the extracted line from the main buffer*/
            client_buffer.erase(0, pos + 1);

            /*Handle backspaces and strip invisible characters*/
            std::string request = "";
            for (char c : raw_request)
            {
                if (c == '\b' || c == 127) /*If user pressed Backspace or Delete*/
                {
                    /*Ensure we do not pop from an empty string*/
                    if (!request.empty())
                    {
                        request.pop_back(); /*Delete the previous character*/
                    }
                }
                else if (c >= 32 && c <= 126) /*Only keep standard characters*/
                {
                    request += c; /*Build the sanitized string*/
                }
            }

            /*Log command with ip address*/
            printf("[COMMAND] %s executed: %s\n", client_ip.c_str(), request.c_str());

            /*Parse raw text*/
            std::istringstream iss(request);
            std::string cmd, key, val;
            iss >> cmd >> key;
            if (iss)
            {
                /*Get the rest of the line as the value*/
                getline(iss >> std::ws, val);
            }

            std::string response;

            /*Check which command and validate it*/
            if (cmd == "SET")
            {
                if (key.empty() || val.empty())
                {
                    response = "ERROR: SET command requires both a key and a value\n";
                }
                else
                {
                    /*Pass to database*/
                    response = db.set(key, val);
                }
            }
            else if (cmd == "GET")
            {
                if (key.empty())
                {
                    response = "ERROR: GET command requires a key\n";
                }
                else
                {
                    /*Fetch from database*/
                    response = db.get(key);
                }
            }
            else if (cmd == "DEL")
            {
                if (key.empty())
                {
                    response = "ERROR: DEL command requires a key\n";
                }
                else
                {
                    /*Delete from database*/
                    response = db.del(key);
                }
            }
            else if (cmd == "KEYS")
            {
                /*Fetch all keys from database*/
                response = db.keys();
            }
            else if (cmd.empty())
            {
                /*Ignore empty lines caused by the user pressing enter repeatedly*/
                continue;
            }
            else
            {
                /*If invalid command return this*/
                response = "ERROR: Unknown command '" + cmd + "'\n";
            }

            /*Format response for Telnet compatibility*/
            std::string formatted_response;
            for (size_t i = 0; i < response.length(); ++i)
            {
                /*Ensure every \n is preceded by \r so it displays correctly in terminals*/
                if (response[i] == '\n' && (i == 0 || response[i - 1] != '\r'))
                {
                    formatted_response += "\r\n";
                }
                else
                {
                    formatted_response += response[i];
                }
            }

            /*Send response back to socket*/
            send(client_socket, formatted_response.c_str(), formatted_response.length(), 0);
        }
    }

    /*Close socket for client when done*/
    closesocket(client_socket);
}

/*Main function*/
void Server::start()
{
    printf("LimpDB is running on port %d\n", port);

    /*Infinite loop to continuously accept new client connections*/
    while (true)
    {
        /*Hold the incoming client's ip*/
        sockaddr_in client_addr;
#ifdef _WIN32
        int client_len = sizeof(client_addr);
#else
        socklen_t client_len = sizeof(client_addr);
#endif

        /*Listen and wait for client to connect, Thread pauses here until someone connects*/
        SOCKET client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);

        if (client_socket == INVALID_SOCKET)
        {
            printf("Accept failed.\n"); /*Connection failed*/
            continue;
        }

        /*Convert the raw binary IP address into a readable string*/
        char ip_buffer[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(client_addr.sin_addr), ip_buffer, INET_ADDRSTRLEN);
        std::string client_ip(ip_buffer);

        printf("[CONNECTION] Client connected from IP: %s\n", client_ip.c_str()); /*Print client ip*/

        /*Create a new thread so server can accept others too.*/
        std::thread(&Server::handle_client, this, client_socket, client_ip).detach();
    }
}