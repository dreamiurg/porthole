#!/usr/bin/env python3
import socket
import sys

s = socket.socket(socket.AF_UNIX)
s.connect("/tmp/claude-0/-home-user/0c9671d8-b79f-5671-b7c5-bd902c1e7614/scratchpad/sock")
s.sendall(("\n".join(sys.argv[1:]) + "\n\n").encode())
s.shutdown(socket.SHUT_WR)
r = b""
while True:
    d = s.recv(65536)
    if not d:
        break
    r += d
print(r.decode())
