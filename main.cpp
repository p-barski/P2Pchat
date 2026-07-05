#include "cxxopts.hpp"
#include <arpa/inet.h>
#include <atomic>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

using std::string;

constexpr int NAME_MAX_LENGTH = 30;
constexpr int DEFAULT_PORT = 3726;
constexpr size_t BUFFER_SIZE = 4096;

std::atomic<bool> running{true};

int receiveMsg(int socketFd, char *buffer) {
  ssize_t length = recv(socketFd, buffer, BUFFER_SIZE - 1, 0);
  if (length <= 0) {
    running = false;
    std::cout << "\n[peer disconnected]\n";
    return length;
  }

  buffer[length] = '\0';
  return length;
}

void receiveLoop(int socketFd, string localName) {
  char buffer[BUFFER_SIZE];
  ssize_t length = receiveMsg(socketFd, buffer);
  if (length <= 0) {
    return;
  }
  string peerName = buffer;

  while (running) {
    ssize_t length = receiveMsg(socketFd, buffer);
    if (length <= 0) {
      break;
    }
    std::cout << "\r" << peerName << "> " << buffer << "\n";
    std::cout << localName << "> " << std::flush;
  }
}

int startListening(int port) {
  int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
  if (serverSocket < 0) {
    perror("socket");
    exit(1);
  }

  int opt = 1;
  setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(port);

  if (bind(serverSocket, (sockaddr *)&address, sizeof(address)) < 0) {
    perror("bind");
    close(serverSocket);
    exit(1);
  }

  if (listen(serverSocket, 1) < 0) {
    perror("listen");
    close(serverSocket);
    exit(1);
  }

  std::cout << "Listening on port " << port << "... waiting for peer\n";

  sockaddr_in peerAddress{};
  socklen_t peerLength = sizeof(peerAddress);
  int connectedSocket =
      accept(serverSocket, (sockaddr *)&peerAddress, &peerLength);
  close(serverSocket);
  if (connectedSocket < 0) {
    perror("accept");
    exit(1);
  }

  std::cout << "Connected\n";
  std::cout << "Type '/exit' to exit the program\n";
  return connectedSocket;
}

int connectToPeer(string ip, int port) {
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(port);

  if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) <= 0) {
    std::cerr << "Invalid IP address: " << ip << "\n";
    exit(1);
  }

  int socketFd = socket(AF_INET, SOCK_STREAM, 0);
  if (socketFd < 0) {
    perror("socket");
    exit(1);
  }

  std::cout << "Connecting to " << ip << ":" << port << "...\n";
  if (connect(socketFd, (sockaddr *)&address, sizeof(address)) < 0) {
    perror("connect");
    close(socketFd);
    exit(1);
  }

  std::cout << "Connected\n";
  std::cout << "Type '/exit' to exit the program\n";
  return socketFd;
}

string getLocalName(cxxopts::ParseResult parsedArgs) {
  if (parsedArgs.count("name")) {
    return parsedArgs["name"].as<string>().substr(0, NAME_MAX_LENGTH);
  }

  string name;
  std::cout << "Name parameter wasn't passed, max name length is " +
                   std::to_string(NAME_MAX_LENGTH) +
                   ", please provide name now: "
            << std::flush;
  while (true) {
    std::getline(std::cin, name);
    if (name.length() != 0) {
      return name.substr(0, NAME_MAX_LENGTH);
    }

    std::cout << "Name can't be an empty string, please provide name now: "
              << std::flush;
  }

  return name;
}

cxxopts::ParseResult parseArgs(int argc, char *argv[]) {
  string nameDescription =
      "Name that will be shown to the peer, max length is " +
      std::to_string(NAME_MAX_LENGTH);
  cxxopts::Options options("p2pchat", "Peer to peer chat over TCP sockets");
  options.add_options()("n,name", nameDescription, cxxopts::value<string>())(
      "l,listen", "Listen for an incoming connection")(
      "c,connect", "Connect to a peer at given IP", cxxopts::value<string>())(
      "p,port", "Port to use",
      cxxopts::value<int>()->default_value(std::to_string(DEFAULT_PORT)))(
      "h,help", "Print usage");

  cxxopts::ParseResult parsedArgs;
  try {
    parsedArgs = options.parse(argc, argv);
  } catch (cxxopts::exceptions::incorrect_argument_type &e) {
    std::cerr << e.what() << "\n";
    exit(1);
  }

  if (parsedArgs.count("help") ||
      (!parsedArgs.count("listen") && !parsedArgs.count("connect"))) {
    std::cout << options.help() << "\n";
    std::cout << "Examples:\n";
    std::cout << "  ./p2pchat --listen\n";
    std::cout << "  ./p2pchat --connect 192.168.1.5\n";
    exit(0);
  }
  return parsedArgs;
}

int main(int argc, char *argv[]) {
  auto parsedArgs = parseArgs(argc, argv);

  string localName = getLocalName(parsedArgs);
  int port = parsedArgs["port"].as<int>();
  int socketFd;

  if (parsedArgs.count("listen")) {
    socketFd = startListening(port);
  } else {
    socketFd = connectToPeer(parsedArgs["connect"].as<string>(), port);
  }

  std::thread receiveThread(receiveLoop, socketFd, localName);

  string line = localName; // name as first message
  do {
    if (!running) {
      break;
    }
    ssize_t sent = send(socketFd, line.c_str(), line.size(), 0);
    if (sent < 0) {
      perror("send");
      break;
    }
    if (line == "/exit") {
      break;
    }
    std::cout << localName << "> " << std::flush;
  } while (std::getline(std::cin, line));

  running = false;
  shutdown(socketFd, SHUT_RDWR); // otherwise receiving thread is blocked
  close(socketFd);
  receiveThread.join();
  return 0;
}
