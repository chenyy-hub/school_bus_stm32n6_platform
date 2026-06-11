import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(__file__)))

from protocol import Status, decode_status, encode_status


class ProtocolTests(unittest.TestCase):
    def test_status_round_trip(self):
        status = Status("EMERGENCY", True, True, 91, -5, 120, 8, False, True, True)
        self.assertEqual(decode_status(encode_status(status)), status)

    def test_short_frame_rejected(self):
        with self.assertRaises(ValueError):
            decode_status(b"\x00")


if __name__ == "__main__":
    unittest.main()

