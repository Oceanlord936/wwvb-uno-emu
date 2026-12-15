"""Sets the Arduino's DS3231 to official UTC from NRC Canada (time.nrc.ca).

Asks the NTP server how far this PC's clock is off, opens the Arduino's serial port,
and sends "T YYYY MM DD hh mm ss" so that the line finishes arriving exactly at the
start of that second. Close the Serial Monitor first: only one program can use the port.

Usage: python set_rtc.py [COM port]   (default: the first Arduino found by USB ID)
"""

import socket
import struct
import sys
import time

import serial
import serial.tools.list_ports

NTP_SERVER = "time.nrc.ca"
NTP_TO_UNIX = 2208988800          # seconds from 1900-01-01 to 1970-01-01
ARDUINO_VID = 0x2341
BAUD = 9600


def ntp_offset(server):
    """Returns (offset, round_trip): seconds to add to time.time() to get the server's UTC."""
    request = b"\x1b" + 47 * b"\0"   # NTP version 3, client mode
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.settimeout(3)
        t1 = time.time()
        sock.sendto(request, (server, 123))
        data, _ = sock.recvfrom(48)
        t4 = time.time()

    def stamp(offset):
        sec, frac = struct.unpack("!II", data[offset:offset + 8])
        return sec - NTP_TO_UNIX + frac / 2**32

    t2, t3 = stamp(32), stamp(40)
    return ((t2 - t1) + (t3 - t4)) / 2, (t4 - t1) - (t3 - t2)


def find_port():
    """Returns the COM port of the first Arduino (USB vendor ID 0x2341)."""
    for p in serial.tools.list_ports.comports():
        if p.vid == ARDUINO_VID:
            return p.device
    sys.exit("No Arduino found. Is it plugged in?")


def wait_until(target, offset):
    """Sleeps until the corrected clock (time.time() + offset) reaches target."""
    while True:
        left = target - (time.time() + offset)
        if left <= 0:
            return
        time.sleep(left - 0.02 if left > 0.03 else 0)   # sleep, then spin for the last ms


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else find_port()

    offset, round_trip = ntp_offset(NTP_SERVER)
    print(f"{NTP_SERVER}: this PC is {-offset:+.3f} s off (round trip {round_trip * 1000:.0f} ms)")

    try:
        ser = serial.Serial(port, BAUD, timeout=0.2)
    except serial.SerialException:
        sys.exit(f"Cannot open {port}. Close the Serial Monitor and try again.")

    with ser:
        # Opening the port restarts the Uno; wait for its startup message.
        deadline = time.time() + 5
        while time.time() < deadline:
            if b"To set the clock" in ser.readline():
                break

        # Pick a whole second at least 1.5 s ahead, and send so the line ends exactly then.
        target = int(time.time() + offset) + 2
        line = time.strftime("T %Y %m %d %H %M %S\n", time.gmtime(target)).encode()
        send_time = target - len(line) * 10 / BAUD    # 10 bits per character on the wire

        wait_until(send_time, offset)
        ser.write(line)
        ser.flush()
        print(f"sent {line.decode().strip()} on {port}")

        # Show a few seconds of the Arduino's output next to the official time.
        end = time.time() + 4
        while time.time() < end:
            reply = ser.readline().decode(errors="replace").strip()
            if reply:
                now = time.time() + offset
                official = time.strftime("%H:%M:%S", time.gmtime(now)) + f".{int(now % 1 * 1000):03d}"
                print(f"  arduino: {reply:<28} official: {official}")


if __name__ == "__main__":
    main()
