import socket
import subprocess
import sys
import time

PORT = 27191
server = subprocess.Popen([sys.argv[1], str(PORT)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
clients = []
extra = None
try:
    time.sleep(0.4)
    for i in range(30):
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.settimeout(1.0)
        s.sendto(b"JOIN", ("127.0.0.1", PORT))
        data, _ = s.recvfrom(128)
        assert data.startswith(b"WELCOME "), (i, data)
        clients.append(s)

    extra = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    extra.settimeout(1.0)
    extra.sendto(b"JOIN", ("127.0.0.1", PORT))
    data, _ = extra.recvfrom(128)
    assert data == b"FULL", data

    # Invalid floating-point coordinates must not poison the shared world state.
    clients[0].sendto(b"MOVE nan inf -inf", ("127.0.0.1", PORT))
    clients[1].settimeout(0.2)
    try:
        clients[1].recvfrom(2048)
        raise AssertionError("server broadcast invalid coordinates")
    except socket.timeout:
        pass

    # Numeric prefixes followed by junk must not be accepted as valid coordinates.
    clients[0].sendto(b"MOVE 1 2 3garbage", ("127.0.0.1", PORT))
    clients[1].settimeout(0.2)
    try:
        clients[1].recvfrom(2048)
        raise AssertionError("server accepted trailing garbage in movement packet")
    except socket.timeout:
        pass

    clients[0].sendto(b"MOVE 12.5 1.0 -7.25", ("127.0.0.1", PORT))
    clients[1].settimeout(1.0)
    snapshot, _ = clients[1].recvfrom(2048)
    assert snapshot.startswith(b"STATE "), snapshot
    assert b"12.500" in snapshot and b"-7.250" in snapshot, snapshot

    # A connected peer cannot teleport thousands of units in one update.
    clients[0].sendto(b"MOVE 9000 1 9000", ("127.0.0.1", PORT))
    clients[1].settimeout(0.2)
    try:
        clients[1].recvfrom(2048)
        raise AssertionError("server broadcast an implausible movement jump")
    except socket.timeout:
        pass

    # A clean LEAVE must release capacity immediately.
    clients[0].sendto(b"LEAVE", ("127.0.0.1", PORT))
    time.sleep(0.1)
    extra.sendto(b"JOIN", ("127.0.0.1", PORT))
    data, _ = extra.recvfrom(128)
    assert data.startswith(b"WELCOME "), data

    print("UDP integration passed: 30 slots, overflow rejection, movement validation, leave/rejoin")
finally:
    for s in clients:
        s.close()
    if extra:
        extra.close()
    server.terminate()
    try:
        server.wait(timeout=2)
    except subprocess.TimeoutExpired:
        server.kill()
