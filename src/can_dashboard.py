#!/usr/bin/env python3

import can
import cantools
import time


CAN_INTERFACE = "vcan0"
DBC_FILE = "dbc/vehicle.dbc"


def main():

    # Load DBC
    db = cantools.database.load_file(DBC_FILE)

    # Open SocketCAN interface
    bus = can.interface.Bus(
        channel=CAN_INTERFACE,
        interface="socketcan"
    )

    print("DBC CAN Dashboard started")
    print("Interface :", CAN_INTERFACE)
    print("DBC       :", DBC_FILE)

    speed = 0.0
    rpm = 0
    coolant = 0.0
    fuel = 0.0
    battery = 0.0
    ambient = 0.0

    while True:

        # Wait for CAN frame
        msg = bus.recv(timeout=1.0)

        if msg is None:
            continue

        try:
            # Decode using DBC
            decoded = db.decode_message(
                msg.arbitration_id,
                msg.data
            )

        except Exception:
            # Ignore CAN messages that are not
            # defined in the DBC
            continue

        # VehicleData - 0x100
        if msg.arbitration_id == 0x100:

            if "VehicleSpeed" in decoded:
                speed = decoded["VehicleSpeed"]

            if "EngineRPM" in decoded:
                rpm = decoded["EngineRPM"]

            if "CoolantTemperature" in decoded:
                coolant = decoded["CoolantTemperature"]


        # VehicleStatus - 0x101
        elif msg.arbitration_id == 0x101:

            if "FuelLevel" in decoded:
                fuel = decoded["FuelLevel"]

            if "BatteryVoltage" in decoded:
                battery = decoded["BatteryVoltage"]


        # AmbientData - 0x102
        elif msg.arbitration_id == 0x102:

            if "AmbientTemperature" in decoded:
                ambient = decoded["AmbientTemperature"]


        # Clear terminal and display dashboard
        print("\033[2J\033[H", end="")

        print("========================================")
        print("       VEHICLE CAN DASHBOARD")
        print("========================================")
        print()
        print(f"Vehicle Speed       : {speed:6.1f} km/h")
        print(f"Engine RPM          : {rpm:6.0f} rpm")
        print(f"Coolant Temperature : {coolant:6.1f} °C")
        print(f"Fuel Level          : {fuel:6.1f} %")
        print(f"Battery Voltage     : {battery:6.2f} V")
        print(f"Ambient Temperature : {ambient:6.1f} °C")
        print()
        print("CAN Interface       :", CAN_INTERFACE)
        print("DBC Status          : Loaded")
        print("========================================")


if __name__ == "__main__":
    main()
