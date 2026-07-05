Peer to peer chat over TCP sockets. Works only with IPv4.

### Building:

Cmake and g++ required. Run build.sh script.

### Usage:

```
p2pchat [OPTION...]

  -n, --name arg     Name that will be shown to the peer, max length is 30
  -l, --listen       Listen for an incoming connection
  -c, --connect arg  Connect to a peer at given IP
  -p, --port arg     Port to use (default: 3726)
  -h, --help         Print usage

Examples:
  ./p2pchat --listen
  ./p2pchat --connect 192.168.1.5
```
