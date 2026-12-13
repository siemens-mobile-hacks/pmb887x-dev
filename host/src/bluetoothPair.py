import secrets
import signal
import sys
import time

import dbus
import dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib, GLibUnix


class PairingAgent(dbus.service.Object):
    def __init__(self, bus, path, peer):
        super().__init__(bus, path)
        self.peer = peer
        self.pin = str(secrets.randbelow(900000) + 100000)

    @dbus.service.method("org.bluez.Agent1", in_signature="o", out_signature="s")
    def RequestPinCode(self, device):
        if device != self.peer:
            raise dbus.exceptions.DBusException("Unexpected device", name="org.bluez.Error.Rejected")
        return self.pin

    @dbus.service.method("org.bluez.Agent1")
    def Release(self):
        pass

    @dbus.service.method("org.bluez.Agent1")
    def Cancel(self):
        pass


def pair(adapter):
    DBusGMainLoop(set_as_default=True)
    bus = dbus.SystemBus()
    root = dbus.Interface(bus.get_object("org.bluez", "/"), "org.freedesktop.DBus.ObjectManager")
    devices = root.GetManagedObjects()
    path = next(p for p, obj in devices.items() if obj.get("org.bluez.Adapter1", {}).get("Address") == adapter)
    address = "02:" + secrets.token_bytes(5).hex(":").upper()
    peer = path + "/dev_" + address.replace(":", "_")
    if peer in devices:
        sys.exit("Temporary Bluetooth address already exists")

    manager = dbus.Interface(bus.get_object("org.bluez", "/org/bluez"), "org.bluez.AgentManager1")
    agent_path = "/org/pmb887x/agent"
    agent = PairingAgent(bus, agent_path, peer)
    manager.RegisterAgent(agent_path, "KeyboardOnly")
    loop = GLib.MainLoop()

    def stop(*args):
        loop.quit()
        return False

    def failed(error):
        print(error, file=sys.stderr, flush=True)
        stop()

    def start(source, condition):
        if not source.readline():
            info = root.GetManagedObjects().get(peer, {}).get("org.bluez.Device1", {})
            if info.get("Paired") and info.get("Bonded"):
                print("PAIRED", flush=True)
            else:
                print("BlueZ did not retain the temporary link key", file=sys.stderr)
            return stop()
        deadline = time.monotonic() + 1.5
        while True:
            info = root.GetManagedObjects().get(peer, {}).get("org.bluez.Device1", {})
            if info.get("Connected") or time.monotonic() >= deadline:
                break
            time.sleep(0.05)
        if not info.get("Connected") or info.get("Paired") or info.get("Trusted"):
            print(f"Temporary ACL link {address} unavailable, known {bool(info)}", file=sys.stderr)
            return stop()
        device = dbus.Interface(bus.get_object("org.bluez", peer), "org.bluez.Device1")
        device.Pair(reply_handler=lambda: None, error_handler=failed)
        print(agent.pin, flush=True)
        return True

    GLib.io_add_watch(sys.stdin, GLib.IO_IN | GLib.IO_HUP, start)
    GLibUnix.signal_add(GLib.PRIORITY_DEFAULT, signal.SIGTERM, stop)
    GLib.timeout_add_seconds(25, stop)
    try:
        print(address, flush=True)
        loop.run()
    finally:
        if peer in root.GetManagedObjects():
            bluez = dbus.Interface(bus.get_object("org.bluez", path), "org.bluez.Adapter1")
            bluez.RemoveDevice(peer)
            if peer in root.GetManagedObjects():
                sys.exit("Temporary Bluetooth device still present")
        manager.UnregisterAgent(agent_path)
        print("REMOVED", flush=True)


if __name__ == "__main__":
    pair(sys.argv[1])
