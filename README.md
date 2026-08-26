# DNS Resolver (from scratch, in C)

A DNS resolver built from raw UDP sockets — no `getaddrinfo()`, no library 
shortcuts. Hand-crafts DNS packets byte-by-byte following RFC 1035, sends 
them over UDP, and parses the raw binary response.

## Why build this instead of using a library?

DNS lookups are usually one line of code (`getaddrinfo`). This project 
skips that abstraction to understand what's actually happening underneath: 
how a DNS packet is structured, how domain names are encoded on the wire, 
and how DNS name compression works.

## What it does

- Encodes a domain name into DNS wire format (length-prefixed labels)
- Builds a valid 12-byte DNS header + question section
- Sends the query over UDP to 8.8.8.8:53
- Receives and parses the raw response
- Handles DNS name compression (pointer-based name references)
- Extracts and prints resolved IPv4 addresses

## Build & run

```bash
gcc -o resolver resolver.c
./resolver github.com
```

## Sample output
Built packet, 28 bytes total:

12 34 01 00 00 01 00 00 00 00 00 00 06 67 6f 6f 67 6c 65 03 63 6f 6d 00 00 01 00 01 

Sent 28 bytes to 8.8.8.8:53

Received 44 bytes:

12 34 81 80 00 01 00 01 00 00 00 00 06 67 6f 6f 67 6c 65 03 63 6f 6d 00 00 01 00 01 c0 0c 00 01 00 01 00 00 01 2c 00 04 8e fb dd ae 

Server reports 1 answer(s).

Parsed IP addresses:

  142.251.221.174-explain this output

## What I learned

- The DNS wire format and RFC 1035
- Byte-order conversion (`htons`/`ntohs`) and why it matters
- Raw socket programming with UDP (`socket`, `sendto`, `recvfrom`)
- Parsing binary protocols by tracking byte offsets manually
