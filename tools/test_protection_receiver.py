#!/usr/bin/env python3
"""
Test Protection Receiver for ST-LIB ProtectionADJv3Packet
Listens for TCP packets from Nucleo, unpacks 13-bit measurement ID and 3-bit RuleKind.
"""

import socket
import struct

HOST = "0.0.0.0"   # Listen on all interfaces (PC IP should be 192.168.0.9)
PORT = 31          # Port configured in firmware

RULE_NAMES = {
    0: "BELOW",
    1: "ABOVE",
    2: "RANGE",
    3: "EQUALS",
    4: "NOT_EQUALS",
    5: "TIME_ACCUMULATION"
}

KNOWN_MEASUREMENTS = {
    1002: "state_machine_state (enum)",
    1003: "sensor_test_val (float32)",
    1004: "board_temperature (float32)",
    1005: "emergency_button (bool)",
    1006: "bus_voltage (float32)"
}

def main():
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen(1)

    print(f"==================================================")
    print(f"[*] Protection Receiver listening on port {PORT}...")
    print(f"[*] Set your PC IP to 192.168.0.9 (Netmask 255.255.0.0)")
    print(f"[*] Waiting for STM32 Nucleo to connect...")
    print(f"==================================================")

    while True:
        client, addr = server.accept()
        print(f"\n[+] Connected from Nucleo: {addr[0]}:{addr[1]}")

        try:
            while True:
                data = client.recv(1024)
                if not data:
                    print("[-] Nucleo disconnected")
                    break

                if len(data) < 8:
                    print(f"[!] Warning: Short packet received ({len(data)} bytes): {data.hex()}")
                    continue

                # Header is 8 bytes:
                # uint16_t id (packed: 13 bits measurement_id, 3 bits rule_kind)
                # uint8_t hours, minutes, seconds, subseconds
                # uint16_t reserved
                raw_id, hours, minutes, seconds, subseconds, reserved = struct.unpack("<HBBBBH", data[:8])

                measurement_id = raw_id & 0x1FFF
                rule_kind_id = (raw_id >> 13) & 0x07

                rule_str = RULE_NAMES.get(rule_kind_id, f"UNKNOWN({rule_kind_id})")
                meas_desc = KNOWN_MEASUREMENTS.get(measurement_id, "Unknown sensor")

                # Payload value parsing
                payload = data[8:]
                val_str = "None"
                if len(payload) == 4:
                    float_val = struct.unpack("<f", payload)[0]
                    val_str = f"{float_val:.3f} (float32)"
                elif len(payload) == 1:
                    bool_val = bool(payload[0])
                    val_str = f"{bool_val} (bool/uint8)"
                elif len(payload) > 0:
                    val_str = f"Raw hex: {payload.hex()}"

                print(f"[PROTECTION EVENT] {hours:02d}:{minutes:02d}:{seconds:02d}.{subseconds:02d} | "
                      f"Raw ID: 0x{raw_id:04X} ({raw_id}) -> "
                      f"Sensor ID: {measurement_id} [{meas_desc}] | "
                      f"Rule: {rule_str} ({rule_kind_id}) | "
                      f"Value: {val_str}")

        except ConnectionResetError:
            print("[-] Connection reset by peer")
        finally:
            client.close()

if __name__ == "__main__":
    main()
