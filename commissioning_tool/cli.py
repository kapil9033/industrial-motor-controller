#!/usr/bin/env python3
"""Offline commissioning-tool placeholder. Does not access hardware."""
import argparse
import json


def main() -> None:
    parser = argparse.ArgumentParser(description="Motor controller commissioning scaffold (OFFLINE ONLY)")
    parser.add_argument("--show-template", action="store_true", help="Print example diagnostic metadata")
    args = parser.parse_args()
    if args.show_template:
        print(json.dumps({"schema_version": 1, "device": "not-connected", "motor_enabled": False,
                          "status": "OFFLINE_SIMULATION_ONLY"}, indent=2))
    else:
        parser.print_help()


if __name__ == "__main__":
    main()
# TODO: Add tests and read-only diagnostic transport after protocol review.
