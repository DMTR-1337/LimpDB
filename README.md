# LimpDB



**LimpDB** is a multithreaded, in-memory **NoSQL** database I built from scratch using C++. 



The goal was to create a **high-performance** data store without relying on external networking libraries. It implements a **TCP** server, handling the heavy lifting of socket management, thread pooling, and data persistence manually.





# Preview

<img width="800" height="952" alt="image" src="https://github.com/user-attachments/assets/67e80134-fba1-4134-8bbe-79a4a7f75e33" />


## Features



**Multithreading**: Ensure a thread-safe environment using mutex locks.



**Networking**: Built a raw TCP layer that supports both Windows (Winsock) and Linux (POSIX).



**Durability**: Every key is logged to database.aof before being committed to memory, ensuring the database can reconstruct itself after a crash.



**Performance**: Optimized for low latency.



## Build and Setup



The project is entirely standalone and uses CMake.

```bash

git clone https://github.com/dmtr-1337/limpdb.git

cd limpdb

mkdir build && cd build

cmake ..

cmake --build .

```



To run the server:

```bash

./limpdb

```

## How to test it



By default, the server listens on port 6379. You can connect using any tool like netcat or telnet.



Example:

```bash

telnet localhost 6379

```

### Commands



| Command | Usage |
| :--- | :--- |
| SET | SET key value (Supports multi-word values) |
| GET | GET key (Returns the value or a "doesnt exist" error) |
| DEL | DEL key (Removes the entry and updates the AOF) |
| KEYS | KEYS (Lists all keys currently in the store) |



## License



This project is open-source under the GNU General Public License v3.0.

