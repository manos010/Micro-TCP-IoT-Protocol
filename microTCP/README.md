# microTCP
A lightweight TCP implementation using UDP transport layer.

This is the class project for CS-335a (www.csd.uoc.gr/~hy335a/) for the
Fall 2017 semester.

## Build requirements
To build this project `cmake` is needed.

## Build instructions
```bash
mkdir build
cd build
cmake ..
make
```

client server trexoyn microtcp_socket kai microtcp_bind kai microtcp_connect , microtcp_accept antistoixa kai etsi edraionetai h 3way xeirapsia

o client diabazei dedomena apo ena arxeio kai ta stelnei meso microtcp_send
o server lamvanei afta ta dedomena meso tis microtcp_recv 

katholi tin diarkeia tis metaforas ginontai elegxoi opos meso to checksum, out of order packets
flowcontrol, retransmissions, congestion control
molis teleiosei i diadikasia metaforas dedomenon o client zita ton termatismo ths sindesis kai meso enos 4 way handshake termatizetai i sindesh

ΑΠΟΔΟΣΗ TCP
Data received: 0.013039 MB
Transfer time: 0.000399 seconds
Throughput achieved: 32.702462 MB/s



AΠΟΔΟΣΗ MICROTCP
Data received: 0.013039 MB
Transfer time: 0.000559 seconds
Throughput achieved: 23.308250 MB/s



performance 23.308250/32.702462 = 0.712736858


odigies

gcc -I../../lib ../../test/test_microtcp_server.c ../../lib/microtcp.c -o server
gcc -I../../lib ../../test/test_microtcp_client.c ../../lib/microtcp.c -o client

gcc -I../../lib last_server.c ../../lib/microtcp.c -o server
gcc -I../../lib new_client.c ../../lib/microtcp.c -o client


server: ./bandwidth_test -s -p 8080 -f file_to_send -m (-m gia microtcp)

client: ./bandwidth_test -p 8080 -f band_file -a 127.0.0.1 -m
