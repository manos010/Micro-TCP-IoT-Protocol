#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include "../lib/microtcp.h"
#define SERVER_PORT 5000
#define BUFFER_SIZE 1024

int main() {
    microtcp_sock_t client_socket;
    struct sockaddr_in server_addr;

    /* 1. Create the socket */
    client_socket = microtcp_socket(AF_INET, SOCK_DGRAM, 0);
    if (client_socket.sd < 0) {
        fprintf(stderr, "Client: Failed to create socket\n");
        exit(EXIT_FAILURE);
    }

    /* 2. Define the server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    /* Use the loopback address if the server is running locally */
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(SERVER_PORT);

    /* 3. Connect to the server (handshake via microtcp_connect) */
    if (microtcp_connect(&client_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        fprintf(stderr, "Client: Failed to connect to the server\n");
        exit(EXIT_FAILURE);
    }
    printf("Client: Connection established with the server.\n");

    /* 4. Open the file to send */
    FILE *fp = fopen("file_to_send", "rb");
    if (!fp) {
        perror("Client: Failed to open file for sending");
        exit(EXIT_FAILURE);
    }

    /* 5. Read file and send data in chunks */
    uint8_t buffer[BUFFER_SIZE];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, fp)) > 0) {
        if (microtcp_send(&client_socket, buffer, bytes_read, 0) < 0) {
            fprintf(stderr, "Client: Failed to send data\n");
            fclose(fp);
            exit(EXIT_FAILURE);
        }
    }
    fclose(fp);
    printf("Client: File transfer completed.\n");

    /*memset(client_socket.recvbuf, 0, MICROTCP_RECVBUF_LEN);
    client_socket.buf_fill_level = 0; // Reset the buffer fill level
    printf("Client: The receive buffer has been cleared.\n");*/

    /* 6. Terminate the connection from the client side */
    if (microtcp_shutdown(&client_socket, SHUTDOWN_CLIENT) != 0) {
        fprintf(stderr, "Client: Failed to shut down the connection\n");
        exit(EXIT_FAILURE);
    }
    printf("Client: Connection closed.\n");

    return 0;
}
