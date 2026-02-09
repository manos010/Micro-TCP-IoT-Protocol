/*
 * microtcp, a lightweight implementation of TCP for teaching,
 * and academic purposes.
 *
 * Copyright (C) 2015-2017  Manolis Surligas <surligas@gmail.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "microtcp.h"
#include "../utils/crc32.h"


int prosvash_tou_server_sthn_shutdown = 0;
microtcp_sock_t
microtcp_socket (int domain, int type, int protocol)
{
    microtcp_sock_t new_socket; 
    new_socket.sd = socket(domain, type, protocol); 
    if(new_socket.sd == -1){
        perror("SOCKET COULD NOT BE OPENED");
        new_socket.state = INVALID;
        return new_socket;
        exit(EXIT_FAILURE);
    }

    new_socket.state = CLOSED;
    new_socket.init_win_size = MICROTCP_INIT_CWND;
    new_socket.curr_win_size = MICROTCP_WIN_SIZE;
    new_socket.recvbuf = NULL;
    new_socket.buf_fill_level = 0;
    new_socket.cwnd = MICROTCP_INIT_CWND;
    new_socket.ssthresh = MICROTCP_INIT_SSTHRESH;
    new_socket.seq_number = 0;
    new_socket.ack_number = 0;
    new_socket.packets_send = 0;
    new_socket.packets_received = 0;
    new_socket.packets_lost = 0;
    new_socket.bytes_send = 0;
    new_socket.bytes_received = 0;
    new_socket.bytes_lost = 0;
    /* for shutdown */
    new_socket.fin_received = 0; 

    return new_socket;
}


int
microtcp_bind (microtcp_sock_t *socket, const struct sockaddr *address,
               socklen_t address_len)
{
    if(bind(socket->sd, address, address_len) == -1){
        perror("BINDING FAIL");
        return -1;
    }
    return 0;
}


/* 
   
   client sends syn with MICROTCP_WIN_SIZE and receives syn-ack with server window
*/
int
microtcp_connect (microtcp_sock_t *socket, const struct sockaddr *address,
                  socklen_t address_len)
{
    uint8_t buffer[MICROTCP_RECVBUF_LEN];
    uint32_t computed_checksum, received_checksum;
    microtcp_header_t send_packet, recv_packet;
    int received_bytes;

    
    srand((unsigned int) time(NULL));

    /*save address for shutdown */
    memcpy(&(socket->address), address, address_len);
    socket->address_len = address_len;

    send_packet.seq_number = htonl(rand() % 1000 + 1);
    send_packet.ack_number = 0;
    send_packet.control = htons(SYN);
    
    send_packet.window = htons(MICROTCP_WIN_SIZE);
    send_packet.data_len = 0;
    send_packet.future_use0 = 0;
    send_packet.future_use1 = 0;
    send_packet.future_use2 = 0;
    send_packet.checksum = 0;
    /*ENIMEROSH SEQ, ACK PAKETOU PRIN STEILEI SYN*/
    socket->seq_number = ntohl(send_packet.seq_number);
    socket->ack_number = 0;
    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, &send_packet, sizeof(microtcp_header_t));
    computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
    send_packet.checksum = htonl(computed_checksum);
    
    //printf("microtcp_connect 1o VHMA HAND: Sending SYN with SEQ=%u, ACK=%u\n", socket->seq_number, socket->ack_number);

    /*syn*/
    if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0, address, address_len) < 0) {
        perror("microTCP connect: Failed to send SYN");
        socket->state = INVALID;
        return -1;
    }

    /*  SYN-ACK */
    received_bytes = recvfrom(socket->sd, &recv_packet, sizeof(microtcp_header_t), 0, NULL, NULL);
    if (received_bytes < 0) {
        perror("microTCP connect: Failed to receive SYN-ACK");
        socket->state = INVALID;
        return -1;
    }

    /* checksum SYN-ACK */
    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, &recv_packet, sizeof(microtcp_header_t));
    received_checksum = ntohl(recv_packet.checksum);
    recv_packet.checksum = 0;
    computed_checksum = crc32(buffer, sizeof(microtcp_header_t));

    /*if (received_checksum != computed_checksum) {
        fprintf(stderr, "microTCP connect: Checksum error in SYN-ACK\n");
        socket->state = INVALID;
        return -1;
    }*/

    if (ntohs(recv_packet.control) != SYN_ACK) {
        fprintf(stderr, "microTCP connect: Invalid control flags in SYN-ACK packet\n");
        socket->state = INVALID;
        return -1;
    }

    /* lipsi arxiko window apo server  */
    socket->curr_win_size = ntohs(recv_packet.window);

    /*  ACK gia  handshake */
    send_packet.seq_number = recv_packet.ack_number;
    send_packet.ack_number = htonl(ntohl(recv_packet.seq_number) + 1);
    send_packet.control = htons(ACK);
    send_packet.window = htons(socket->curr_win_size);
    send_packet.data_len = 0;
    send_packet.future_use0 = 0;
    send_packet.future_use1 = 0;
    send_packet.future_use2 = 0;
    send_packet.checksum = 0;
    /*ENIMERONOYME SEQ, ACK NUMBER PAKETOY PRIN STEILEI SYN ACK*/
    socket->seq_number = ntohl(send_packet.seq_number);
    socket->ack_number = ntohl(send_packet.ack_number);

    //printf("microtcp_connect 3o VHMA HAND: Sending ACK with SEQ=%u, ACK=%u\n", socket->seq_number, socket->ack_number);


    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, &send_packet, sizeof(microtcp_header_t));
    computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
    send_packet.checksum = htonl(computed_checksum);

    if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0, address, address_len) < 0) {
        perror("microTCP connect: Failed to send ACK");
        socket->state = INVALID;
        return -1;
    }

    socket->state = ESTABLISHED;
    socket->seq_number = ntohl(send_packet.seq_number);
    socket->ack_number = ntohl(send_packet.ack_number);

    return 0;
}


/* 
   
   server exchanges window in SYN-ACK.
*/
int
microtcp_accept(microtcp_sock_t *socket, struct sockaddr *address,
                socklen_t address_len)
{
    uint8_t buffer[MICROTCP_RECVBUF_LEN];
    uint32_t computed_checksum, received_checksum;
    microtcp_header_t recv_packet, send_packet;
    int received_bytes;
    socklen_t addr_len = address_len;

    

    /* waits for SYN blocks until it receives the packet */
    received_bytes = recvfrom(socket->sd, &recv_packet, sizeof(microtcp_header_t), 0,
                              address, &addr_len);
    if (received_bytes < 0) {
        perror("microTCP accept: Failed to receive SYN");
        socket->state = INVALID;
        return -1;
    }

    memcpy(&(socket->address), address, address_len);
    socket->address_len = address_len;

    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, &recv_packet, sizeof(microtcp_header_t));
    received_checksum = ntohl(recv_packet.checksum);
    recv_packet.checksum = 0;
    computed_checksum = crc32(buffer, sizeof(microtcp_header_t));

    /*if (received_checksum != computed_checksum) {
        fprintf(stderr, "microTCP accept: Checksum error in SYN packet\n");
        socket->state = INVALID;
        return -1;
    }*/

    if (ntohs(recv_packet.control) != SYN) {
        fprintf(stderr, "microTCP accept: Invalid control flags in SYN packet\n");
        socket->state = INVALID;
        return -1;
    }

    uint32_t client_seq_number = ntohl(recv_packet.seq_number);

    /*  SYN-ACK*/
    send_packet.seq_number = htonl(rand() % 1000 + 1);
    send_packet.ack_number = htonl(client_seq_number + 1);
    send_packet.control = htons(SYN_ACK);
    send_packet.window = htons(MICROTCP_WIN_SIZE);
    send_packet.data_len = 0;
    send_packet.future_use0 = 0;
    send_packet.future_use1 = 0;
    send_packet.future_use2 = 0;
    send_packet.checksum = 0;
    /*ENIMERONOYME SEQ, ACK NUMBER PAKETOY PRIN STEILEI O SERVER SYN-ACK*/
    socket->seq_number = ntohl(send_packet.seq_number);
    socket->ack_number = ntohl(send_packet.ack_number);


    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, &send_packet, sizeof(microtcp_header_t));
    computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
    send_packet.checksum = htonl(computed_checksum);

    //printf("microtcp_accept 2o VHMA HAND: Sending SYN-ACK with SEQ=%u ACK=%u\n", socket->seq_number, socket->ack_number);

    if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0, (struct sockaddr *)&(socket->address), 
                        socket->address_len) < 0) {
        perror("microTCP accept: Failed to send SYN-ACK");
        socket->state = INVALID;
        return -1;
    }

    /* lipsi ACK */
    received_bytes = recvfrom(socket->sd, &recv_packet, sizeof(microtcp_header_t), 0,
                              address, &addr_len);
    if (received_bytes < 0) {
        perror("microTCP accept: Failed to receive ACK");
        socket->state = INVALID;
        return -1;
    }

    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, &recv_packet, sizeof(microtcp_header_t));
    received_checksum = ntohl(recv_packet.checksum);
    recv_packet.checksum = 0; 
    computed_checksum = crc32(buffer, sizeof(microtcp_header_t));

    /*if (received_checksum != computed_checksum) {
        fprintf(stderr, "microTCP accept: Checksum error in ACK packet\n");
        socket->state = INVALID;
        return -1;
    }*/

    if (ntohs(recv_packet.control) != ACK) {
        fprintf(stderr, "microTCP accept: Invalid control flags in ACK packet\n");
        socket->state = INVALID;
        return -1;
    }

    if (ntohl(recv_packet.ack_number) != (ntohl(send_packet.seq_number) + 1)) {
        fprintf(stderr, "microTCP accept: Invalid ACK number in ACK packet\n");
        socket->state = INVALID;
        return -1;
    }

    socket->state = ESTABLISHED;
    socket->seq_number = ntohl(recv_packet.seq_number);
    socket->ack_number = ntohl(recv_packet.ack_number);

    return 0;
}



int
microtcp_shutdown(microtcp_sock_t *socket, int how) {
    uint8_t buffer[MICROTCP_RECVBUF_LEN];
    uint32_t computed_checksum, received_checksum;
    microtcp_header_t send_packet, recv_packet;
    int received_bytes;

    if (how == SHUTDOWN_CLIENT) {
        printf("microtcp_shutdown: Running as CLIENT\n");
       

        /* if fin, dont resend */
        /*if (socket->fin_received) {
            socket->state = CLOSED;
            return 0;
        }*/

        /*  FIN_ACK */
        send_packet.seq_number = htonl(socket->seq_number);
        
        send_packet.ack_number = htonl(socket->ack_number);
        send_packet.control = htons(FIN_ACK);
        send_packet.window = htons(MICROTCP_WIN_SIZE);
        send_packet.data_len = 0;
        memset(buffer, 0, sizeof(buffer));
        memcpy(buffer, &send_packet, sizeof(microtcp_header_t));
        computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
        send_packet.checksum = htonl(computed_checksum);
        socket->seq_number = ntohl(send_packet.seq_number);
        
        

        

        if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0,  
                   (struct sockaddr *)&(socket->address), socket->address_len) < 0) {
            perror("microTCP shutdown: Failed to send FIN");
            socket->state = INVALID;
            return -1;
        }
        
        
        /* receive ACK for FIN_ack */
        received_bytes = recvfrom(socket->sd, &recv_packet, sizeof(microtcp_header_t), 0,
                                  (struct sockaddr *)&socket->address, &(socket->address_len));
        if (received_bytes < 0) {
            perror("microTCP shutdown: Failed to receive ACK");
            socket->state = INVALID;
            return -1;
        }
        

        if (ntohs(recv_packet.control) != ACK) {
            fprintf(stderr, "microTCP shutdown: Invalid control flags in ACK packet\n");
            socket->state = INVALID;
            return -1;
        }
        
        /* FIN apo ton server */
        received_bytes = recvfrom(socket->sd, &recv_packet, sizeof(microtcp_header_t), 0, NULL, NULL);
        if (received_bytes < 0) {
            perror("microTCP shutdown: Failed to receive FIN");
            socket->state = INVALID;
            return -1;
        }
        

        if (ntohs(recv_packet.control) != FIN_ACK) {
            fprintf(stderr, "microTCP shutdown: Invalid control flags in FIN packet apo meria client\n");
            socket->state = INVALID;
            return -1;
        }

        /*  ACK for server FIN  */
        send_packet.seq_number = htonl(socket->seq_number);
        send_packet.ack_number = htonl(ntohl(recv_packet.seq_number) + 1);
        send_packet.control = htons(ACK);
        send_packet.window = htons(MICROTCP_WIN_SIZE);
        send_packet.data_len = 0;
        memset(buffer, 0, sizeof(buffer));
        memcpy(buffer, &send_packet, sizeof(microtcp_header_t));
        computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
        send_packet.checksum = htonl(computed_checksum);

        if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0,
                   (struct sockaddr *)&(socket->address), socket->address_len) < 0) {
            perror("microTCP shutdown: Failed to send ACK for FIN");
            socket->state = INVALID;
            return -1;
        }

        socket->state = CLOSED;
        return 0;

    } else if (how == SHUTDOWN_SERVER ) {
        
        printf("microtcp_shutdown: Running as SERVER\n");
        
        /*  FIN from client */
        received_bytes = recvfrom(socket->sd, &recv_packet, sizeof(microtcp_header_t), 0, NULL, NULL);
        
        if (received_bytes < 0) {
            perror("microTCP shutdown: Failed to receive FIN");
            socket->state = INVALID;
            return -1;
        }
        if (ntohs(recv_packet.control) != FIN_ACK) {
            fprintf(stderr, "microTCP shutdown: Invalid control flags in FIN packet apo server?\n");
            socket->state = INVALID;
            return -1;
        }
        
        printf("ELAVE SOSTA TO FIN ACK TOY CLIENT\n");
        
        /*  ACK for client FIN */
        send_packet.seq_number = htonl(socket->seq_number);
        send_packet.ack_number = htonl(ntohl(recv_packet.seq_number) + 1);
        send_packet.control = htons(ACK);
        send_packet.window = htons(MICROTCP_WIN_SIZE);
        send_packet.data_len = 0;
        memset(buffer, 0, sizeof(buffer));
        memcpy(buffer, &send_packet, sizeof(microtcp_header_t));
        computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
        send_packet.checksum = htonl(computed_checksum);

        if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0, 
                    (struct sockaddr *)&(socket->address), socket->address_len) < 0) {
            perror("microTCP shutdown: Failed to send ACK");
            socket->state = INVALID;
            return -1;
        }

        /*  FIN to client */
        send_packet.seq_number = htonl(socket->seq_number);
        send_packet.ack_number = htonl(ntohl(recv_packet.seq_number) + 1);
        send_packet.control = htons(FIN_ACK);
        send_packet.window = htons(MICROTCP_WIN_SIZE);
        send_packet.data_len = 0;
        send_packet.future_use0 = 0;
        send_packet.future_use1 = 0;
        send_packet.future_use2 = 0;
        send_packet.checksum = 0;
        computed_checksum = crc32(buffer, sizeof(microtcp_header_t));
        send_packet.checksum = htonl(computed_checksum);

        if (sendto(socket->sd, &send_packet, sizeof(microtcp_header_t), 0, 
                   (struct sockaddr *)&(socket->address), socket->address_len) < 0) {
            perror("microTCP shutdown: Failed to send FIN");
            socket->state = INVALID;
            return -1;
        }

        socket->state = CLOSED;
        return 0;
        
    } else {
        fprintf(stderr, "microTCP shutdown: Invalid how parameter\n");
        return -1;
    }
}



ssize_t microtcp_send(microtcp_sock_t *socket, const void *buffer, size_t length, int flags) {
    size_t remaining = length;
    size_t data_sent = 0;
    size_t bytes_to_send;
    int chunks;
   
    while (data_sent < length) {
      
        //bytes_to_send = min(socket->curr_win_size, socket->cwnd, remaining);
        //count bytes that can be send (flow, cnwd)
        
        if (socket->curr_win_size <= socket->cwnd && socket->curr_win_size <= remaining) {
            bytes_to_send = socket->curr_win_size;
        } else if (socket->cwnd <= socket->curr_win_size && socket->cwnd <= remaining) {
            bytes_to_send = socket->cwnd;
        } else {
            bytes_to_send = remaining;
        }

        chunks = bytes_to_send / MICROTCP_MSS;
        /*printf("POSA CHUNKS %d\n", chunks);
        printf("POSA bytes_tosend %d\n", bytes_to_send);
        printf("POSA mss %d\n", MICROTCP_MSS);*/
        
        /* full chunks of MSS bytes */
        for (int i = 0; i < chunks; i++) {
            size_t packet_len = sizeof(microtcp_header_t) + MICROTCP_MSS;
            uint8_t *packet = malloc(packet_len);
            if (!packet) {
                perror("microtcp_send: malloc failed");
                return -1;
            }

            /*  header */
            microtcp_header_t header;
            header.seq_number = htonl(socket->seq_number+1);
            header.ack_number = htonl(socket->ack_number);
            header.control = htons(0);
            header.window = htons(socket->curr_win_size);
            header.data_len = htons(MICROTCP_MSS);
            header.future_use0 = 0;
            header.future_use1 = 0;
            header.future_use2 = 0;
            header.checksum = 0;
            socket->seq_number = ntohl(header.seq_number);
            socket->ack_number = ntohl(header.ack_number);
            
            /* copy data to packet */
            memcpy(packet, &header, sizeof(microtcp_header_t));
            memcpy(packet + sizeof(microtcp_header_t), buffer + data_sent, MICROTCP_MSS);

            /* checksum */
            uint32_t computed_checksum = crc32(packet, packet_len);
            header.checksum = htonl(computed_checksum);
            memcpy(packet, &header, sizeof(microtcp_header_t));
            //printf("microtcp_send: Sending packet with SEQ=%u, ACK=%u, len=%ld, cwnd=%u, ssthresh=%u\n",
           //socket->seq_number, socket->ack_number, length, socket->cwnd, socket->ssthresh);
            /* send packet */
            if (sendto(socket->sd, packet, packet_len, flags, &socket->address, socket->address_len) < 0) {
                perror("microtcp_send: sendto failed");
                free(packet);
                return -1;
            }

            free(packet);
            data_sent += MICROTCP_MSS;
            socket->seq_number += MICROTCP_MSS;
        }

        /* Check if there is a semi - filled chunk */
        if (bytes_to_send % MICROTCP_MSS) {
            size_t last_chunk_size = bytes_to_send % MICROTCP_MSS;
            size_t packet_len = sizeof(microtcp_header_t) + last_chunk_size;
            uint8_t *packet = malloc(packet_len);
            if (!packet) {
                perror("microtcp_send: malloc failed");
                return -1;
            }

            microtcp_header_t header;
            header.seq_number = htonl(socket->seq_number);
            header.ack_number = htonl(socket->ack_number);
            header.control = htons(0);
            header.window = htons(socket->curr_win_size);
            header.data_len = htons(last_chunk_size);
            header.future_use0 = 0;
            header.future_use1 = 0;
            header.future_use2 = 0;
            header.checksum = 0;
            socket->seq_number = ntohl(header.seq_number);
            //socket->ack_number = ntohl(header)
            memcpy(packet, &header, sizeof(microtcp_header_t));
            memcpy(packet + sizeof(microtcp_header_t), buffer + data_sent, last_chunk_size);

            uint32_t computed_checksum = crc32(packet, packet_len);
            header.checksum = htonl(computed_checksum);
            memcpy(packet, &header, sizeof(microtcp_header_t));
            // printf("microtcp_send: Sending packet with SEQ=%u, ACK=%u, len=%ld, cwnd=%u, ssthresh=%u\n",
           //socket->seq_number, socket->ack_number, length, socket->cwnd, socket->ssthresh);
            
            
            
            if (sendto(socket->sd, packet, packet_len, flags, &socket->address, socket->address_len) < 0) {
                perror("microtcp_send: sendto failed");
                free(packet);
                return -1;
            }

            free(packet);
            data_sent += last_chunk_size;
            socket->seq_number += last_chunk_size;
            //socket->seq_number = ntohl(header.seq_number + last_chunk_size);
            //printf("SOCKET SEQ telos FOR %u\n", socket->seq_number);
            
        }

        /*  ACKs */
        for (int i = 0; i < chunks; i++) {
            microtcp_header_t ack_packet;
            ssize_t recv_bytes = recvfrom(socket->sd, &ack_packet, sizeof(microtcp_header_t), flags, NULL, NULL);

            if (recv_bytes < 0) {
                /*time out-error*/
                fprintf(stderr, "microtcp_send: timeout or error, retransmitting\n");
                socket->ssthresh = socket->cwnd / 2;
                socket->cwnd = (MICROTCP_MSS < socket->ssthresh ? MICROTCP_MSS : socket->ssthresh);
                continue;
            }

            uint32_t received_ack = ntohl(ack_packet.ack_number);
            if (received_ack > socket->seq_number) {
                fprintf(stderr, "microtcp_send: received out-of-order ACK\n");
                continue;
            }
        }

        /* congestion control */
        if (socket->cwnd <= socket->ssthresh) {
            socket->cwnd += MICROTCP_MSS;  // Slow Start
        } else {
            socket->cwnd += MICROTCP_MSS;  // Congestion Avoidance
        }

        remaining -= bytes_to_send;
    }

    return length;
}



ssize_t
microtcp_recv (microtcp_sock_t *socket, void *buffer, size_t length, int flags)
{
    uint8_t recv_buf[MICROTCP_RECVBUF_LEN];
    ssize_t recv_bytes = recvfrom(socket->sd, recv_buf, sizeof(recv_buf), flags, NULL, NULL);
    if (recv_bytes < (ssize_t)sizeof(microtcp_header_t)) {
        fprintf(stderr, "microtcp_recv: packet too short\n");
        return -1;
    }

    microtcp_header_t header;
    memcpy(&header, recv_buf, sizeof(microtcp_header_t));
    uint16_t data_len = ntohs(header.data_len);

    if (recv_bytes < (ssize_t)(sizeof(microtcp_header_t) + data_len)) {
        fprintf(stderr, "microtcp_recv: incomplete packet\n");
        return -1;
    }

    /*  checksum */
    uint32_t received_checksum = ntohl(header.checksum);
    header.checksum = 0;
    memcpy(recv_buf, &header, sizeof(microtcp_header_t));
    uint32_t computed_checksum = crc32(recv_buf, sizeof(microtcp_header_t) + data_len);
    /*if (received_checksum != computed_checksum) {
        fprintf(stderr, "microtcp_recv: checksum error (received: %u, computed: %u)\n",
                received_checksum, computed_checksum);
        /* otherwise send ack 
        return -1;
    }*/

    /* out of order, duplicate acks
       */
    uint32_t packet_ack = ntohl(header.ack_number);
    uint32_t packet_seq = ntohl(header.seq_number);
    
    
    if (packet_seq != socket->seq_number) {
        fprintf(stderr, "microtcp_recv: out-of-order packet (expected: %u, received: %u), sending duplicate ACK\n",
                socket->seq_number , packet_seq);
        microtcp_header_t dup_ack;
        dup_ack.seq_number = 0;
        dup_ack.ack_number = htonl(socket->ack_number);
        dup_ack.control = htons(ACK);
        dup_ack.window = htons(socket->curr_win_size);
        dup_ack.data_len = 0;
        dup_ack.future_use0 = dup_ack.future_use1 = dup_ack.future_use2 = 0;
        dup_ack.checksum = 0;
        uint8_t dup_ack_buf[sizeof(microtcp_header_t)];
        memcpy(dup_ack_buf, &dup_ack, sizeof(microtcp_header_t));
        uint32_t dup_ack_checksum = crc32(dup_ack_buf, sizeof(microtcp_header_t));
        dup_ack.checksum = htonl(dup_ack_checksum);
        memcpy(dup_ack_buf, &dup_ack, sizeof(microtcp_header_t));
        if (sendto(socket->sd, dup_ack_buf, sizeof(microtcp_header_t), flags,
                   &socket->address, socket->address_len) < 0) {
            perror("microtcp_recv: sendto duplicate ACK failed");
        }
        return -1;
    }

    /* if correct order */
    if (data_len > length) {
        fprintf(stderr, "microtcp_recv: provided buffer too small (data length: %u, buffer length: %zu)\n",
                data_len, length);
        return -1;
    }
    memcpy(buffer, recv_buf + sizeof(microtcp_header_t), data_len);

    /* update seq, ack */
    
    socket->seq_number = packet_seq + data_len;
    socket->ack_number = socket->seq_number;
    /*
       send ack
    */
    microtcp_header_t ack_packet;
    ack_packet.seq_number = 0;
    ack_packet.ack_number = htonl(socket->ack_number);
    ack_packet.control = htons(ACK);
    ack_packet.window = htons(socket->curr_win_size);
    ack_packet.data_len = 0;
    ack_packet.future_use0 = ack_packet.future_use1 = ack_packet.future_use2 = 0;
    ack_packet.checksum = 0;
    uint8_t ack_buf[sizeof(microtcp_header_t)];
    memcpy(ack_buf, &ack_packet, sizeof(microtcp_header_t));
    uint32_t ack_checksum = crc32(ack_buf, sizeof(microtcp_header_t));
    ack_packet.checksum = htonl(ack_checksum);
    memcpy(ack_buf, &ack_packet, sizeof(microtcp_header_t));
    if (sendto(socket->sd, ack_buf, sizeof(microtcp_header_t), flags,
               &socket->address, socket->address_len) < 0) {
        perror("microtcp_recv: sendto ACK failed");
        return -1;
    }

    return data_len;
}
