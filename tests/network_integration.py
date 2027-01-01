import socket
import subprocess
import sys
import time

server = subprocess.Popen([sys.argv[1], "27191"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
clients = []
try:
    time.sleep(0.4)
    for i in range(30):
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.settimeout(1.0)
        s.sendto(b"JOIN", ("127.0.0.1", 27191))
        data, _ = s.recvfrom(128)
        assert data.startswith(b"WELCOME "), (i, data)
        clients.append(s)
    extra = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    extra.settimeout(1.0)
    extra.sendto(b"JOIN", ("127.0.0.1", 27191))
    data, _ = extra.recvfrom(128)
    assert data == b"FULL", data
    clients[0].sendto(b"MOVE 12.5 1.0 -7.25", ("127.0.0.1", 27191))
    snapshot, _ = clients[1].recvfrom(2048)
    assert snapshot.startswith(b"STATE "), snapshot
    assert b"12.500" in snapshot and b"-7.250" in snapshot, snapshot
    print("UDP server integration test passed: 30 seats, full rejection, movement snapshot")
finally:
    for s in clients:
        s.close()
    server.terminate()
    try:
        server.wait(timeout=2)
    except subprocess.TimeoutExpired:
        server.kill()
