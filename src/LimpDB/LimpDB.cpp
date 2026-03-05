#include "LimpDB.hpp"
#include <sstream>
#include <iostream>
#include <mutex>
/*Constructor loads data from disk and opens file for appending*/
LimpDB::LimpDB(const std::string& filename)
{
    std::ifstream infile(filename);
    std::string line, cmd, key, val;

    while (getline(infile, line))
    {
        std::istringstream iss(line);
        iss >> cmd >> key >> val;
        if (cmd == "SET")
        {
            store[key] = val;
        }
        else if (cmd == "DEL")
        {
            store.erase(key);
        }
    }
    infile.close();

    aof.open(filename, std::ios::app);
}

/*Destructor to clean up and close the file*/
LimpDB::~LimpDB()
{
    if (aof.is_open())
    {
        aof.close();
    }
}

/*Private helper func*/
void LimpDB::log_command(const std::string& cmd)
{
    if (aof.is_open())
    {
        aof << cmd << std::endl;
    }
}

/*Public functions*/

/*Set a key*/
std::string LimpDB::set(const std::string& key, const std::string& val)
{
    std::unique_lock<std::shared_mutex> lock(rw_lock); /*Mutex lock for reading*/
    store[key] = val;
    log_command("SET " + key + " " + val);
    return "OK\n";
}

/*Retrieve a value by its key*/
std::string LimpDB::get(const std::string& key)
{
    std::shared_lock<std::shared_mutex> lock(rw_lock); /*Mutex lock for reading*/
    if (store.find(key) != store.end())
    {
        return store[key] + "\n";
    }

    /*If key is not found in the map*/
    return "ERROR: Key '" + key + "' does not exist.\n";
}

/*Delete a key*/
std::string LimpDB::del(const std::string& key)
{
    std::unique_lock<std::shared_mutex> lock(rw_lock); /*Mutex lock for reading*/
    if (store.erase(key))
    {
        log_command("DEL " + key);
        return "SUCCESS: Key '" + key + "' deleted.\n";
    }

    /*If key was already gone or never existed*/
    return "ERROR: Cannot delete. Key '" + key + "' does not exist.\n";
}

/*Return a list of all keys*/
std::string LimpDB::keys()
{
    std::shared_lock<std::shared_mutex> lock(rw_lock); /*Mutex lock for reading*/

    if (store.empty())
    {
        return "(empty)\n";
    }

    std::string result = "Current keys:\n";
    for (const auto& pair : store)
    {
        result += pair.first + "\n";
    }

    return result;

}
