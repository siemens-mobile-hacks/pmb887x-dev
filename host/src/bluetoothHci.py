import asyncio
import json
import secrets
import sys

from bumble import core, hci, l2cap, pairing, rfcomm
from bumble.device import Device, DeviceConfiguration
from bumble.transport import open_transport


class PinDelegate(pairing.PairingDelegate):
    def __init__(self):
        super().__init__(self.IoCapability.KEYBOARD_INPUT_ONLY)
        self.pin = str(secrets.randbelow(900000) + 100000)

    async def get_string(self, max_length):
        return self.pin if len(self.pin) <= max_length else None


async def discovery(device):
    while command := await asyncio.to_thread(sys.stdin.readline):
        if command.startswith("ACL "):
            _, state, remote = command.split()
            address = hci.Address(remote, hci.Address.PUBLIC_DEVICE_ADDRESS)
            expect_connected = state == "CONNECTED"
            async with asyncio.timeout(3 if expect_connected else 25):
                while (device.find_connection_by_bd_addr(address) is not None) != expect_connected:
                    await asyncio.sleep(0.1)
            print(state, flush=True)
            continue
        if command.strip() == "REMOTE":
            version = device.host.local_version
            features = int(device.host.local_lmp_features) & ((1 << 64) - 1)
            print(int(version.lmp_version), version.company_identifier, version.lmp_subversion,
                  features.to_bytes(8, "little").hex(), device.name.encode().hex(), flush=True)
            continue
        if command.strip() != "ADDRESS":
            raise ValueError("Invalid discovery command")

        address = hci.Address("02:" + secrets.token_bytes(5).hex(":"), hci.Address.PUBLIC_DEVICE_ADDRESS)
        connected = asyncio.get_running_loop().create_future()

        def on_connection(peer):
            if peer.peer_address == address and not connected.done():
                connected.set_result(peer)

        device.on(device.EVENT_CONNECTION, on_connection)
        print(address.to_string(False), flush=True)
        if (await asyncio.to_thread(sys.stdin.readline)).strip() != "PAIR":
            raise ValueError("Expected PAIR")
        connection = await asyncio.wait_for(connected, 2)
        device.remove_listener(device.EVENT_CONNECTION, on_connection)
        delegate = PinDelegate()
        device.pairing_config_factory = lambda peer: pairing.PairingConfig(
            delegate=delegate if peer == connection else pairing.PairingDelegate()
        )
        print(delegate.pin, flush=True)
        await asyncio.wait_for(connection.authenticate(), 5)
        await device.send_async_command(hci.HCI_Set_Connection_Encryption_Command(
            connection_handle=connection.handle, encryption_enable=1,
        ))
        if not await device.get_link_key(address):
            raise RuntimeError("Missing link key after pairing")
        print("PAIRED", flush=True)
        await asyncio.to_thread(sys.stdin.readline)
        await device.keystore.delete(str(address))
        if await device.get_link_key(address):
            raise RuntimeError("Failed to remove the temporary link key")
        print("REMOVED", flush=True)
        return


async def page(device, remote, outcome):
    disconnected = asyncio.Event()
    try:
        connection = await device.connect_classic(remote, timeout=8)
    except core.ConnectionError as error:
        if outcome != "REJECT" or error.error_code != hci.HCI_CONNECTION_REJECTED_DUE_TO_UNACCEPTABLE_BD_ADDR_ERROR:
            raise
        return
    if outcome != "DISCONNECT":
        raise RuntimeError("Unexpected ACL connection")
    connection.on("disconnection", lambda *_: disconnected.set())
    await asyncio.wait_for(disconnected.wait(), 8)


async def receive_sco(device, remote):
    loop = asyncio.get_running_loop()
    request = loop.create_future()
    connected = loop.create_future()
    device.once(device.EVENT_SCO_REQUEST, lambda connection, _: request.set_result(connection))
    device.once(device.EVENT_SCO_CONNECTION, connected.set_result)
    print(device.public_address.to_string(False), flush=True)

    peer = await asyncio.wait_for(request, 8)
    if peer.peer_address.to_string(False) != remote.upper():
        raise RuntimeError(f"Unexpected peer {peer.peer_address}")
    await device.send_async_command(hci.HCI_Accept_Synchronous_Connection_Request_Command(
        bd_addr=peer.peer_address, transmit_bandwidth=8000, receive_bandwidth=8000, max_latency=0xFFFF,
        voice_setting=0x60, retransmission_effort=0, packet_type=0x03C4,
    ))
    sco = await asyncio.wait_for(connected, 3)
    audio = asyncio.Queue()
    sco.sink = audio.put_nowait
    for _ in range(12):
        packet = await asyncio.wait_for(audio.get(), 2)
        if packet.packet_status or not packet.data or len(packet.data) % 2:
            raise ValueError("Invalid SCO audio packet")
        device.host.send_sco_sdu(sco.handle, bytes(len(packet.data)))
    sco.sink = None
    print("AUDIO", flush=True)
    await asyncio.to_thread(sys.stdin.readline)


async def exchange(channel, incoming, stream):
    while line := await asyncio.to_thread(sys.stdin.readline):
        packets = [bytes.fromhex(value) for value in line.split()]
        for packet in packets:
            channel.write(packet)
        reply = bytearray()
        for packet in packets:
            part = await asyncio.wait_for(incoming.get(), 2)
            if stream:
                while len(part) < len(packet):
                    part += await asyncio.wait_for(incoming.get(), 2)
            if len(part) != len(packet):
                raise ValueError(f"Expected {len(packet)} bytes, received {len(part)}")
            reply.extend(part)
        if not incoming.empty():
            raise ValueError("Unexpected data after Bluetooth reply")
        print(reply.hex(), flush=True)


async def run(transport):
    config = DeviceConfiguration(
        name="PMB887x host", class_of_device=0x10010C, classic_enabled=True, le_enabled=False,
        classic_sc_enabled=False, classic_ssp_enabled=False,
    )
    async with await open_transport(transport) as link:
        device = Device.from_config_with_hci(config, link.source, link.sink)
        await device.power_on()
        print("READY", flush=True)
        remote, protocol, parameter = json.loads(await asyncio.to_thread(sys.stdin.readline))
        if protocol == "SCO":
            await receive_sco(device, remote)
            return
        if protocol == "DISCOVERY":
            await device.send_sync_command(hci.HCI_Write_Default_Link_Policy_Settings_Command(
                default_link_policy_settings=0x0004,
            ))
        stream = protocol == "RFCOMM"
        opened = asyncio.get_running_loop().create_future()
        incoming = asyncio.Queue()

        def accept(channel):
            connection = channel.multiplexer.l2cap_channel.connection if stream else channel.connection
            if opened.done():
                return
            if connection.peer_address.to_string(False) != remote.upper():
                opened.set_exception(RuntimeError(f"Unexpected peer {connection.peer_address}"))
                return
            channel.sink = incoming.put_nowait
            opened.set_result(channel)

        if stream:
            rfcomm.Server(device).listen(accept, int(parameter), max_frame_size=96)
        elif protocol == "L2CAP":
            device.create_l2cap_server(l2cap.ClassicChannelSpec(psm=int(parameter), mtu=672), accept)
        elif protocol not in ("PAGE", "DISCOVERY"):
            raise ValueError(f"Unsupported HCI peer protocol {protocol}")

        print(device.public_address.to_string(False), flush=True)
        if protocol == "PAGE":
            await page(device, remote, parameter)
        elif protocol == "DISCOVERY":
            await discovery(device)
        else:
            channel = await asyncio.wait_for(opened, 15)
            await exchange(channel, incoming, stream)


if __name__ == "__main__":
    asyncio.run(run(*sys.argv[1:]))
