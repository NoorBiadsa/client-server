#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <thread>
#include <mutex>
//Noor Biadsa 213308711
//Wesam jamhoor 212488399
using namespace std;

// Define a struct to represent a vertex in the graph
struct Vertex {
    int id;
    vector<int> neighbors;
};

// Define a struct to represent a request and its corresponding response
struct RequestResponse {
    int startVertex;
    int endVertex;
    vector<int> shortestPath;
};

// Function to read the CSV file and populate the graph
unordered_map<int, Vertex> readCSV(const string& filename) {
    ifstream file(filename);
    unordered_map<int, Vertex> graph;
    string line;
    while (getline(file, line)) {
        istringstream iss(line);
        int v1, v2;
        if (!(iss >> v1 >> v2)) {
            return {}; // Return empty graph on invalid line
        }
        // Add edge to both vertices since the graph is undirected
        graph[v1].id = v1;
        graph[v1].neighbors.push_back(v2);
        graph[v2].id = v2;
        graph[v2].neighbors.push_back(v1);
    }
    return graph;
}

// BFS Algorithm to find the shortest path
vector<int> BFS(const unordered_map<int, Vertex>& graph, int start, int end) {
    vector<int> path;
    queue<int> q;
    unordered_map<int, int> parent;
    unordered_map<int, bool> visited;

    q.push(start);
    visited[start] = true;

    while (!q.empty()) {
        int current = q.front();
        q.pop();

        if (current == end) {
            // Reconstruct path
            int node = end;
            while (node != start) {
                path.push_back(node);
                node = parent[node];
            }
            path.push_back(start);
            reverse(path.begin(), path.end());
            return path;
        }

        for (int neighbor : graph.at(current).neighbors) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                parent[neighbor] = current;
                q.push(neighbor);
            }
        }
    }

    // If no path found
    return path;
}

// Function to handle client requests
void handleClient(int clientSocket, const unordered_map<int, Vertex>& graph, mutex& mtx, vector<RequestResponse>& lastRequests) {
    // Read data from client
    char buffer[1024] = {0};
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived == -1) {
        cerr << "Error: Failed to receive data from client" << endl;
        close(clientSocket);
        return;
    }
    buffer[bytesReceived] = '\0'; // Null-terminate the received data

    // Parse client request (assuming it contains two integers separated by a space)
    stringstream ss(buffer);
    int startVertex, endVertex;
    if (!(ss >> startVertex >> endVertex)) {
        cerr << "Error: Failed to parse client request" << endl;
        close(clientSocket);
        return;
    }

    // Check if the request matches a previously stored response
    mtx.lock();
    for (const auto& reqRes : lastRequests) {
        if (reqRes.startVertex == startVertex && reqRes.endVertex == endVertex) {
            // Send the previously calculated shortest path
            string response;
            for (int vertex : reqRes.shortestPath) {
                response += to_string(vertex) + " ";
            }
            response += "\n";
            send(clientSocket, response.c_str(), response.length(), 0);
            mtx.unlock();
            close(clientSocket);
            return;
        }
    }
    mtx.unlock();

    // Process client request (find shortest path using BFS)
    vector<int> shortestPath = BFS(graph, startVertex, endVertex);
    cout << "Shortest path from " << v1 << " to " << v2 << ": ";
for (int vertex : shortestPath) {
    cout << vertex << " ";
}
cout << endl;
    // Send response back to client
    string response;
    for (int vertex : shortestPath) {
        response += to_string(vertex) + " ";
    }
    response += "\n";
    send(clientSocket, response.c_str(), response.length(), 0);

    // Store the request and response
    mtx.lock();
    RequestResponse reqRes = {startVertex, endVertex, shortestPath};
    if (lastRequests.size() >= 10) {
        lastRequests.erase(lastRequests.begin()); // Remove the oldest request-response pair
    }
    lastRequests.push_back(reqRes);
    mtx.unlock();

    // Close client socket
    close(clientSocket);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <filename> <port>" << endl;
        return 1;
    }

    string filename = argv[1];
    int port = stoi(argv[2]);

    // Read CSV file and populate the graph
    unordered_map<int, Vertex> graph = readCSV(filename);
    if (graph.empty()) {
        cerr << "Error: Failed to read graph from file" << endl;
        return 1;
    }

    // Create socket
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        cerr << "Error: Failed to create socket" << endl;
        return 1;
    }

    // Bind socket to port (with retry mechanism)
    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    int bindResult;
    do {
        bindResult = bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
        if (bindResult == -1) {
            cerr << "Error: Failed to bind socket, retrying in 5 seconds..." << endl;
            this_thread::sleep_for(chrono::seconds(5)); // Retry after 5 seconds
        }
    } while (bindResult == -1);

    // Listen for connections
    if (listen(serverSocket, 5) == -1) {
        cerr << "Error: Failed to listen for connections" << endl;
        close(serverSocket);
        return 1;
    }

    cout << "Server listening on port " << port << "..." << endl;

    // Vector to store the last 10 requests and responses
    vector<RequestResponse> lastRequests;
    // Mutex to ensure thread safety when accessing lastRequests
    mutex mtx;

    // Accept connections and handle client requests
    while (true) {
        int clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == -1) {
            cerr << "Error: Failed to accept connection" << endl;
            continue;
        }

        // Create a new thread to handle the client request
        thread clientThread(handleClient, clientSocket, ref(graph), ref(mtx), ref(lastRequests));
        clientThread.detach(); // Detach the thread to allow it to run independently
    }

    // Close server socket (this part is unreachable in this implementation)
    close(serverSocket);

    return 0;
}

