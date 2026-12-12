import errno
import os
import select
import socket
import sys


def exchange(peer, packets, size, stream):
    for packet in packets:
        if stream:
            peer.sendall(packet)
        elif peer.send(packet) != size:
            raise OSError("Short L2CAP write")

    reply = bytearray()
    for _ in packets:
        if stream:
            while len(reply) < size:
                chunk = peer.recv(size - len(reply) + 1)
                if not chunk:
                    raise OSError("RFCOMM disconnected")
                reply.extend(chunk)
            if len(reply) != size:
                raise OSError("Excess RFCOMM data")
        else:
            packet = peer.recv(size + 1)
            if len(packet) != size:
                raise OSError(f"Received {len(packet)} bytes in an L2CAP SDU, expected {size}")
            reply.extend(packet)
    if select.select([peer], [], [], 0)[0]:
        raise OSError("Unexpected data after Bluetooth reply")
    return reply


def listen(adapter, remote, protocol, channel):
    stream = protocol == "RFCOMM"
    kind = socket.SOCK_STREAM if stream else socket.SOCK_SEQPACKET
    transport = socket.BTPROTO_RFCOMM if stream else socket.BTPROTO_L2CAP
    if protocol == "PAGE":
        with socket.socket(socket.AF_BLUETOOTH, kind, transport) as client:
            client.bind((adapter, 0))
            client.setblocking(False)
            error = client.connect_ex((remote, 0x10F1))
            if error not in (0, errno.EINPROGRESS):
                raise OSError(error, os.strerror(error))
            print("READY", flush=True)
            if not select.select([], [client], [], 8)[1]:
                raise TimeoutError("Bluetooth page timed out")
            error = client.getsockopt(socket.SOL_SOCKET, socket.SO_ERROR)
            expected = {"REJECT": errno.ECONNREFUSED, "DISCONNECT": errno.ECONNRESET}[channel]
            if not error:
                raise OSError("Unexpected L2CAP connection during ACL paging")
            if error != expected:
                raise OSError(error, os.strerror(error))
        return
    if protocol == "SCO":
        transport = socket.BTPROTO_SCO
    with socket.socket(socket.AF_BLUETOOTH, kind, transport) as server:
        server.bind(adapter if protocol == "SCO" else (adapter, int(channel)))
        server.listen(1)
        server.settimeout(15)
        print("READY", flush=True)
        peer, address = server.accept()

    with peer:
        source = address if protocol == "SCO" else address[0]
        if source.upper() != remote.upper():
            raise OSError(f"Unexpected Bluetooth peer {source}")
        peer.settimeout(2)
        if protocol == "SCO":
            for _ in range(12):
                audio = peer.recv(512)
                if not audio or len(audio) % 2:
                    raise OSError("Invalid SCO audio packet")
                peer.sendall(bytes(len(audio)))
            print("AUDIO", flush=True)
            sys.stdin.readline()
            return
        for line in sys.stdin:
            packets = [bytes.fromhex(value) for value in line.split()]
            reply = exchange(peer, packets, len(packets[0]), stream)
            print(reply.hex(), flush=True)
        try:
            if peer.recv(1):
                raise OSError("Unexpected data before Bluetooth disconnect")
        except ConnectionResetError:
            pass


if __name__ == "__main__":
    try:
        listen(*sys.argv[1:])
    except OSError as error:
        sys.exit(str(error))
