# Replication

## Transport

Datagrams are capped at the MTU of 1200 bytes with a 14 byte header. Reliable packets are kept in a ring of
256 slots and resent after 180 ms, at most 6 times; after that the sequence is abandoned and the connection is
considered degraded.

## Handshake

The server answers the first handshake with a cookie derived from the client address and a secret that rotates
every 30 s, and keeps no state until the client echoes it. This bounds the cost of spoofed source floods.

## Rates and timeouts

| Setting | Value |
|---|---|
| Client rate cap | 100000 bytes/s |
| Keep-alive | 200 ms |
| Initial connect timeout | 30 s |
| Connection timeout | 45 s |
| Ack window | 32 packets |

## Constraints

- Handshake packets bypass the bandwidth throttle so a saturated connection can still reconnect.
- `Broadcast` uses unreliable packets; state that must not be lost goes through `SendReliable`.
- Actors replicate at 30 Hz within a 12000 cm relevancy radius; priority decays by 0.5 per second of silence.
