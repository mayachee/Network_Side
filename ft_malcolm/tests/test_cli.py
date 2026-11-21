import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


ADDRESSES = ["192.0.2.1", "02:00:00:00:00:01", "192.0.2.2", "02:00:00:00:00:02"]
REQUEST = bytes.fromhex(
    "ff ff ff ff ff ff  02 00 00 00 00 02  08 06 "  # Ethernet
    "00 01  08 00  06 04  00 01 "                # ARP request header
    "02 00 00 00 00 02  c0 00 02 02 "             # Sender
    "00 00 00 00 00 00  c0 00 02 01"              # Requested address
)
MATCH = "Matching broadcast ARP request.\n"
NO_MATCH = "No matching broadcast ARP request.\n"


class MalcolmTests(unittest.TestCase):
    def run_cli(self, *args):
        return subprocess.run(
            [str(EXECUTABLE), *args], capture_output=True, text=True, timeout=5
        )

    def run_frame(self, data):
        with tempfile.TemporaryDirectory() as directory:
            frame = Path(directory) / "saved frame.bin"
            frame.write_bytes(data)
            return self.run_cli(*ADDRESSES, str(frame))

    def assert_error(self, result, message):
        self.assertEqual(result.returncode, 1, result)
        self.assertEqual(result.stdout, "")
        self.assertIn(message, result.stderr)

    def assert_success(self, result, message):
        self.assertEqual(result.returncode, 0, result)
        self.assertEqual(result.stdout, message)
        self.assertEqual(result.stderr, "")

    def test_argument_count(self):
        for args in ([], ADDRESSES[:3], [*ADDRESSES, "frame.bin", "extra"]):
            with self.subTest(args=args):
                self.assert_error(self.run_cli(*args), "Usage:")

    def test_valid_addresses(self):
        for args in (
            ADDRESSES,
            ["0.0.0.0", "aA:bB:cC:dD:eE:fF", "255.255.255.255", "FF:FF:FF:FF:FF:FF"],
        ):
            with self.subTest(args=args):
                self.assert_success(self.run_cli(*args), "IPv4 and MAC arguments are valid.\n")

    def test_invalid_ipv4(self):
        for index in (0, 2):
            for value in ("", "192.0.2", "192.0.2.256", "192.0.02.1", "192..2.1",
                          "192.0.2.-1", "192.0.2.1 ", "192.0.2.1."):
                with self.subTest(index=index, value=value):
                    args = ADDRESSES.copy()
                    args[index] = value
                    self.assert_error(self.run_cli(*args), "invalid IPv4 address")

    def test_invalid_mac(self):
        for index in (1, 3):
            for value in ("", "02:00:00:00:00", "02:00:00:00:00:GG",
                          "02-00-00-00-00-01", "2:00:00:00:00:01"):
                with self.subTest(index=index, value=value):
                    args = ADDRESSES.copy()
                    args[index] = value
                    self.assert_error(self.run_cli(*args), "invalid MAC address")

    def test_matching_request(self):
        self.assert_success(self.run_frame(REQUEST), MATCH)

    def test_matching_request_with_ethernet_padding(self):
        self.assert_success(self.run_frame(REQUEST + bytes(18)), MATCH)

    def test_nonmatching_frames(self):
        changes = {
            "unicast destination": (0, 2),
            "different Ethernet sender": (11, 3),
            "different EtherType": (13, 0),
            "different hardware type": (15, 2),
            "different protocol type": (17, 6),
            "unexpected hardware address size": (18, 5),
            "unexpected protocol address size": (19, 16),
            "reply opcode": (21, 2),
            "different ARP sender MAC": (27, 3),
            "different ARP sender IP": (31, 3),
            "different requested IP": (41, 3),
        }
        for field, (offset, value) in changes.items():
            with self.subTest(field=field):
                frame = bytearray(REQUEST)
                frame[offset] = value
                self.assert_success(self.run_frame(frame), NO_MATCH)

    def test_all_truncated_frame_lengths(self):
        for length in range(len(REQUEST)):
            with self.subTest(length=length):
                self.assert_error(self.run_frame(REQUEST[:length]), "cannot read a complete frame")

    def test_missing_frame_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "missing.bin"
            self.assert_error(self.run_cli(*ADDRESSES, str(path)), "missing.bin")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python3 tests/test_cli.py /path/to/ft_malcolm")
    EXECUTABLE = Path(sys.argv[1]).resolve(strict=True)
    unittest.main(argv=[sys.argv[0]], verbosity=2)
