import csv
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

EXE = Path(sys.argv.pop(1)).resolve()
ROOT = Path(__file__).resolve().parent.parent
SAFE_STOP, GAVE_UP, CRASH = 3, 4, 99


class ProcessTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.dir = Path(directory.name)

    def run_program(self, name, protections, *args, expect=0, timeout=60):
        log = self.dir / f"{name}.csv"
        result = subprocess.run(
            [EXE, "--duration", "3", *args, "--realtime", "0", "--log", log,
             "--protections", protections], capture_output=True, text=True, timeout=timeout)
        self.assertEqual(result.returncode, expect, result.stderr)
        return log

    def events(self, log):
        path = Path(f"{log}.events.csv")
        if not path.exists():
            return []
        with open(path, newline="") as file:
            return list(csv.DictReader(file))

    def names(self, log):
        return [e["event"] for e in self.events(log)]

    def assert_same_log(self, log, reference):
        self.assertEqual(log.read_bytes(), reference.read_bytes())

    def test_fault_free_output_is_identical(self):
        for config in sorted((ROOT / "configs").glob("*.cfg")):
            args = ["--config", config, "--watchdog_timeout", "2"]
            reference = self.run_program("reference", "none", *args)
            log = self.run_program("protected", "all", *args)
            self.assert_same_log(log, reference)
            self.assertEqual(self.names(log), [], config.name)

    def test_each_protection_works_alone(self):
        reference = self.run_program("reference", "none")
        for name in ("watchdog", "checkpoint", "checkpoint,crc", "recovery", "validation"):
            log = self.run_program("single", name, "--watchdog_timeout", "2")
            self.assert_same_log(log, reference)

    def test_watchdog_recovers_from_checkpoint(self):
        reference = self.run_program("reference", "none")
        for fault, reason in (("hang", "timeout"), ("overrun", "timeout"), ("crash", "crash")):
            log = self.run_program(fault, "watchdog,checkpoint,crc", "--fault", f"{fault}:237")
            self.assert_same_log(log, reference)
            self.assertEqual(self.names(log), [reason, "restored", "restarted"])
            self.assertEqual(self.events(log)[1]["iteration"], "200")

    def test_checkpoint_interval_and_static_mode(self):
        reference = self.run_program("reference", "none")
        for args, iteration in ((["--checkpoint_interval", "30"], "210"),
                                (["--checkpoint_mode", "static"], "0")):
            log = self.run_program("mode", "watchdog,checkpoint,crc", "--fault", "crash:237", *args)
            self.assert_same_log(log, reference)
            self.assertEqual(self.events(log)[1]["iteration"], iteration)

    def test_watchdog_without_checkpoint_starts_over(self):
        reference = self.run_program("reference", "none")
        log = self.run_program("alone", "watchdog", "--fault", "hang:237")
        self.assert_same_log(log, reference)
        self.assertIn("started_from_beginning", self.names(log))

    def test_hang_without_watchdog_never_ends(self):
        with self.assertRaises(subprocess.TimeoutExpired):
            self.run_program("hang", "checkpoint", "--fault", "hang:10", timeout=2)

    def test_restart_limit(self):
        log = self.run_program("limit", "watchdog", "--fault", "hang:10",
                               "--watchdog_max_restarts", "0", expect=GAVE_UP)
        self.assertEqual(self.names(log), ["timeout", "gave_up"])

    def test_damaged_checkpoints(self):
        reference = self.run_program("reference", "none")

        def crash_damage_resume(name, protections, suffixes):
            log = self.run_program(name, protections, "--fault", "crash:237", expect=CRASH)
            for suffix in suffixes:
                path = Path(f"{log}.ckpt{suffix}")
                data = bytearray(path.read_bytes())
                data[22] ^= 0x10
                path.write_bytes(data)
            return self.run_program(name, protections, "--resume", "1")

        log = crash_damage_resume("crc", "checkpoint,crc", [""])
        self.assert_same_log(log, reference)
        self.assertEqual(self.names(log), ["rejected_crc", "restored"])
        self.assertEqual(self.events(log)[1]["iteration"], "150")

        log = crash_damage_resume("both", "checkpoint,crc", ["", ".prev"])
        self.assert_same_log(log, reference)
        self.assertIn("started_from_beginning", self.names(log))

        log = crash_damage_resume("no_crc", "checkpoint", [""])
        self.assertEqual(self.names(log), ["restored"])
        self.assertNotEqual(log.read_bytes(), reference.read_bytes())

    def test_invalid_setpoint_is_replaced(self):
        for protections, safe in (("validation", True), ("none", False)):
            log = self.run_program("nan", protections, "--setpoint", "nan")
            outputs = [float(line.split(",")[3]) for line in log.read_text().splitlines()[1:]]
            self.assertEqual(all(value == 0.0 for value in outputs), safe)
            self.assertEqual(self.names(log), ["setpoint_invalid"] if safe else [])

    def test_log_directory_is_created(self):
        for protections in ("none", "all"):
            log = self.run_program(f"new_{protections}/nested/run", protections)
            self.assertTrue(log.exists())

    def test_safe_stop_is_not_restarted(self):
        log = self.run_program("safe", "all", "--omega0", "1000", expect=SAFE_STOP)
        self.assertEqual(self.names(log), ["safe_stop"])
        last = log.read_text().splitlines()[-1]
        self.assertEqual(last.split(",")[-1], "0")


if __name__ == "__main__":
    unittest.main()
