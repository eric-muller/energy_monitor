# Software for CircuitSetup Expandable 6 channel ESP32 energy meter.

The emphasis of this system is to measure energy and to have as little dependency as possible on external systems.

## Principles

The energy registers on the ATM90E32 are fine grained: 16 bits integers, in units of 0.01 CF with 1CF typically 1/3200 kWh. In other words, they overflow at 0.2048 kWh. Furthermore, they are reset when read. So we simply read them every second or so, and accumulate the values, to maintain a "since the beginning of time" measurement, much like a utility meter. (Actually, we collect pretty much all the measurement values every second).

We use part of the flash memory to keep a history of the measurements. In the default configuration that means 64 4bytes numbers stored every 5 minutes for a duration of 2 weeks. The interesting property is that we can loose network access for 2 weeks without loosing data. We can also restore the accumulated energy counters across power failures, loosing at most 5 minutes of data.

Every 24 hours, we send the last 24 hours of history via an HTTP PUT request to an external server.

The system can also be controlled and queried via HTTP (it then acts as an HTTP server). This interface is minimalist in style: only GET requests that return the requested data as JSON. To ease things a bit, there is a bunch of bash functions to package the arguments and pretty print the returned values. The interface is maximalist in functionality: it goes from reading and writing individual registers in the ATM90E32 chips to semi automatic calibration and software updates.


## History

The 1 MB datastore is organized in slots, which are arrays of 32 bit values.

The first three values are:
- a timestamp of the record slot creation
- a format number (e.g. to identify what the values are)
- the timestamp of the measurement used to populate the slot

The other values are as they are reported by the ATM90E32, i.e. without conversion. For example, voltages are stored as 16.16 fixed point numbers, in units of 0.01V.

With one record every 5 minutes, that's 288 records/day.

We can trade between the number of values stored and the length of the history:

```
           records      # values  daily    rolls   10k flash
         #       size                      every   cycles

1 Mb = 16384    *  64       13    18 kb    56 d    1500 y
        8192    * 128       29    36 kb    28 d     750 y
        4096    * 256       61    72 kb    14 d     375 y

```

Much of what goes in the datastore can be configured via the HTTP interface.

## Thanks

To CircuitSetup for having developed the hardware, and to those who wrote the code at <https://github.com/CircuitSetup/Expandable-6-Channel-ESP32-Energy-Meter/>.

This project is largely inspired by the EmonESP code.
