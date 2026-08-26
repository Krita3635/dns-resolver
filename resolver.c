#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

struct dns_header {
    uint16_t id;        // random ID, echoed back by the server
    uint16_t flags;      // QR, Opcode, AA, TC, RD, RA, Z, RCODE (bitfields packed in)
    uint16_t qdcount;    // number of questions
    uint16_t ancount;    // number of answer records
    uint16_t nscount;    // number of authority records
    uint16_t arcount;    // number of additional records
};
int encode_dns_name(unsigned char *buf, const char *domain) {
    int pos = 0;          
    int label_start = 0;  

    pos++;                
    label_start = 0;

    for (int i = 0; ; i++) {
        char c = domain[i];
        if (c == '.' || c == '\0') {
        
            buf[label_start] = (unsigned char)(pos - label_start - 1);
            if (c == '\0') break;
            label_start = pos;  
            pos++;               
        } else {
            buf[pos++] = (unsigned char)c;
        }
    }

    buf[pos++] = 0x00;
    return pos;
}

int main(void) {
    const char *domain = "google.com";
    const char *dns_server_ip = "8.8.8.8";
    const int dns_port = 53;

  
    unsigned char packet[512];
    int offset = 0;

    
    struct dns_header header;
    header.id = htons(0x1234);      
    header.flags = htons(0x0100);    
    header.qdcount = htons(1);       
    header.ancount = 0;
    header.nscount = 0;
    header.arcount = 0;

    memcpy(packet + offset, &header, sizeof(header));
    offset += sizeof(header);

   
    int name_len = encode_dns_name(packet + offset, domain);
    offset += name_len;

    uint16_t qtype = htons(1);   
    uint16_t qclass = htons(1);  
    memcpy(packet + offset, &qtype, 2);
    offset += 2;
    memcpy(packet + offset, &qclass, 2);
    offset += 2;

    printf("Built packet, %d bytes total:\n", offset);
    for (int i = 0; i < offset; i++) {
        printf("%02x ", packet[i]);
    }
    printf("\n");

   
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(1);
    }

   
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(dns_port);
    inet_pton(AF_INET, dns_server_ip, &server_addr.sin_addr);

  
    ssize_t sent = sendto(sockfd, packet, offset, 0,
                           (struct sockaddr *)&server_addr, sizeof(server_addr));
    if (sent < 0) {
        perror("sendto failed");
        exit(1);
    }

    printf("Sent %zd bytes to %s:%d\n", sent, dns_server_ip, dns_port);

  
    unsigned char response[512];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);

    ssize_t received = recvfrom(sockfd, response, sizeof(response), 0,
                                 (struct sockaddr *)&from_addr, &from_len);
    if (received < 0) {
        perror("recvfrom failed");
        exit(1);
    }

    printf("Received %zd bytes:\n", received);
    for (int i = 0; i < received; i++) {
        printf("%02x ", response[i]);
    }
    printf("\n");

    close(sockfd);


    struct dns_header resp_header;
    memcpy(&resp_header, response, sizeof(resp_header));
    int resp_ancount = ntohs(resp_header.ancount);

    printf("\nServer reports %d answer(s).\n", resp_ancount);

   
    int pos = sizeof(struct dns_header);


    while (response[pos] != 0x00) {
        pos++;
    }
    pos++;      // skip the terminating zero byte
    pos += 4;   // skip QTYPE + QCLASS

 
    printf("\nParsed IP addresses:\n");
    for (int i = 0; i < resp_ancount; i++) {
        
        if ((response[pos] & 0xC0) == 0xC0) {
            pos += 2;  // compressed pointer, always 2 bytes
        } else {
            while (response[pos] != 0x00) pos++;
            pos++;
        }

        uint16_t type;
        memcpy(&type, response + pos, 2);
        type = ntohs(type);
        pos += 2;  

        pos += 2;  
        pos += 4;  

        uint16_t rdlength;
        memcpy(&rdlength, response + pos, 2);
        rdlength = ntohs(rdlength);
        pos += 2;  

        if (type == 1 && rdlength == 4) {
            
            printf("  %d.%d.%d.%d\n",
                   response[pos], response[pos + 1],
                   response[pos + 2], response[pos + 3]);
        }

        pos += rdlength;
    }

    return 0;
}
