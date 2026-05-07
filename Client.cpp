#include <iostream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h> // Include this header for the close function
//Noor Biadsa 213308711
//Wesam jamhoor 212488399
using namespace std;

int main(int argc, char *argv[]) {
    if (argc != 5) {
        cerr << "Usage: " << argv[0] << " <ip> <port> <v1> <v2>" << endl;
        return 1;
    }

    string ip = argv[1];
    int port = stoi(argv[2]);
    int v1 = stoi(argv[3]);
    int v2 = stoi(argv[4]);

    // Create socket
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == -1) {
        cerr << "Error: Failed to create socket" << endl;
        return 1;
    }

    // Server address
    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    // Connect to server
    if (connect(clientSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == -1) {
        cerr << "Error: Connection failed" << endl;
        return 1;
    }

    // Send data to server
    string message = to_string(v1) + " " + to_string(v2);
    send(clientSocket, message.c_str(), message.length(), 0);

    // Receive response from server
    char buffer[1024] = {0};
    recv(clientSocket, buffer, 1024, 0);
    cout << "Shortest path from " << v1 << " to " << v2 << ": " << buffer << endl;

    // Close socket
    close(clientSocket);

    return 0;
}

