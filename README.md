Network File Sharing

This program allows basic file sharing between a server and client using TCP sockets.

Commands:
- LIST : view files in server directory
- GET <filename> : download file from server
- PUT <filename> <filesize> : upload file to server
- QUIT : close connection

Build:
g++ server.cpp -o server
g++ client.cpp -o client

Run:
./server 9000
./client 127.0.0.1 9000

Server automatically creates a "shared" folder if not present.