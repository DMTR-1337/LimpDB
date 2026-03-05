#ifndef LimpDB_HPP
#define LimpDB_HPP

#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <fstream>

class LimpDB {
private:
    std::unordered_map<std::string, std::string> store;
    std::shared_mutex rw_lock;
    std::ofstream aof;

    void log_command(const std::string& cmd); /*Helper func*/

public:
    LimpDB(const std::string& filename); /*Constructor*/
    ~LimpDB(); /*Destructor*/

    std::string set(const std::string& key, const std::string& val);
    std::string get(const std::string& key);
    std::string del(const std::string& key);

    /*Function to return all keys*/
    std::string keys();
};

#endif // LimpDB_HPP