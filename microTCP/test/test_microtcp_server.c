#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>  
#include "../lib/microtcp.h" 

#define SERVER_PORT 5000
#define BUFFER_SIZE 1024

int main() {
    microtcp_sock_t server_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    struct timespec start_time, end_time; 

    // Δημιουργία socket
    server_socket = microtcp_socket(AF_INET, SOCK_DGRAM, 0);
    if (server_socket.sd < 0) {
        fprintf(stderr, "Failed to create socket\n");
        exit(EXIT_FAILURE);
    }

    // address server
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);

    // Bind του socket
    if (microtcp_bind(&server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        fprintf(stderr, "Bind failed\n");
        exit(EXIT_FAILURE);
    }

    printf("Server: Waiting for connection...\n");

    
    if (microtcp_accept(&server_socket, (struct sockaddr *)&client_addr, client_addr_len) < 0) {
        fprintf(stderr, "Failed to accept connection\n");
        exit(EXIT_FAILURE);
    }
    printf("Server: Connection established with the client.\n");


    FILE *fp = fopen("received_file", "wb");
    if (!fp) {
        perror("Failed to open file for writing");
        exit(EXIT_FAILURE);
    }

    uint8_t buffer[BUFFER_SIZE];
    ssize_t bytes_received;
    ssize_t total_bytes = 0; //total bytes

    // arxikos xronos
    clock_gettime(CLOCK_MONOTONIC_RAW, &start_time);

    
    while ((bytes_received = microtcp_recv(&server_socket, buffer, BUFFER_SIZE, 0)) > 0) {
        fwrite(buffer, 1, bytes_received, fp);
        total_bytes += bytes_received;
    }
    
    // telikos xronos
    clock_gettime(CLOCK_MONOTONIC_RAW, &end_time);

    fclose(fp);

    
    double time_taken = (end_time.tv_sec - start_time.tv_sec) + 
                        (end_time.tv_nsec - start_time.tv_nsec) / 1e9;

    
    double total_mb = total_bytes / (1024.0 * 1024.0);
    double throughput = total_mb / time_taken;

    printf("Data received: %.6f MB\n", total_mb);
    printf("Transfer time: %.6f seconds\n", time_taken);
    printf("Throughput achieved: %.6f MB/s\n", throughput);

    // terminate
    if (microtcp_shutdown(&server_socket, SHUTDOWN_SERVER) != 0) {
        fprintf(stderr, "Failed to shut down connection\n");
        exit(EXIT_FAILURE);
    }
    printf("Server: Connection closed.\n");

    return 0;
}
