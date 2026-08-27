# DBC File Overview

## What is a DBC file?

DBC (CAN Database) is a file format used to describe the structure and
meaning of CAN messages. Raw CAN frames contain identifiers and hexadecimal
data, but a DBC file defines how that data should be interpreted as
engineering signals.

For example, a raw value of 870 could represent 87.0 km/h when a scaling
factor of 0.1 is defined.

## Why is a DBC file required?

A CAN frame by itself does not describe what its bytes represent. A DBC
provides the information required to convert raw CAN data into meaningful
engineering values.

It defines:

- CAN message identifiers
- Message names
- Message length
- Signal names
- Signal start bits
- Signal lengths
- Byte ordering
- Signed/unsigned representation
- Scaling factors
- Offsets
- Minimum and maximum values
- Units
- Transmitters and receivers

## How CAN tools use DBC files

A CAN analysis application receives raw CAN frames from the CAN interface.
The application searches the DBC database for the corresponding CAN ID.

It then extracts each signal according to its start bit and length and applies
the scaling and offset.

The general conversion is:

Physical Value = Raw Value × Scale + Offset

For example:

Raw value = 870

Scale = 0.1

Offset = 0

Physical value:

870 × 0.1 + 0 = 87.0 km/h

Therefore, the CAN tool can display:

Vehicle Speed: 87.0 km/h

instead of:

CAN ID 0x100: 66 03 ...

## DBC and SocketCAN

SocketCAN provides the communication interface between the application and
the CAN network. SocketCAN itself does not require a DBC file to transmit or
receive CAN frames.

The DBC is used at the application/analysis layer to interpret those frames.

The architecture is therefore:

    CAN Transmitter
          |
          v
       SocketCAN
          |
          v
        vcan0
          |
          v
    Raw CAN Frame
          |
          v
       DBC File
          |
          v
   Decoded Engineering
        Signals

## Advantages of DBC

DBC databases provide:

- Standardized signal definitions
- Consistent decoding between tools
- Easier CAN network analysis
- Improved documentation
- Easier debugging
- Automatic signal visualization
- Reduced dependence on manually interpreting hexadecimal data

## Conclusion

A DBC file acts as a communication dictionary for a CAN network. It does not
change the transmitted CAN frame; instead, it tells software how to interpret
the raw CAN data and convert it into meaningful engineering values.
