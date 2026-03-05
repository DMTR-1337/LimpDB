#include "src/LimpDB/LimpDB.hpp"
#include "src/Server/Server.hpp"

int main()
{
   /*Initialize LimpDB*/
    LimpDB db("database.aof");

    /*Initialize the Server*/
    Server server(6379, db);

    /*Block the main thread permanently while it listens for incoming TCP connections*/
    server.start();

    return 0;
}