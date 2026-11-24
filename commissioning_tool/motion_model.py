"""Offline-only motor motion model. NO hardware transport, GPIO or PWM output."""
from dataclasses import dataclass

@dataclass
class MotionModel:
    target_rpm: float = 0.0
    actual_rpm: float = 0.0
    acceleration_rpm_s: float = 150.0
    max_demo_rpm: float = 500.0
    state: str = "STOPPED"

    def command_speed(self, rpm: float) -> bool:
        """Accept a speed target in the permitted simulated range.

        No direct sign reversal while moving: request STOP and reach zero first.
        """
        if self.state == "FAULT" or not -self.max_demo_rpm <= rpm <= self.max_demo_rpm:
            return False
        if rpm != 0 and self.actual_rpm * rpm < 0:
            return False
        if rpm != 0 and self.target_rpm * rpm < 0:
            return False
        self.target_rpm = float(rpm)
        self.state = "RUNNING" if rpm else "STOPPING"
        return True

    def stop(self) -> None:
        self.target_rpm = 0.0
        if self.state != "FAULT":
            self.state = "STOPPING"

    def trip(self) -> None:
        self.target_rpm = 0.0
        self.state = "FAULT"

    def clear_fault(self) -> bool:
        if self.state != "FAULT" or abs(self.actual_rpm) > 0.01:
            return False
        self.state = "STOPPED"
        return True

    def step(self, dt: float) -> None:
        if not 0 < dt <= 0.2:
            raise ValueError("time step must be between 0 and 0.2 seconds")
        # Simulated ramp only. Real motor requires a measured plant and feedback.
        goal = 0.0 if self.state == "FAULT" else self.target_rpm
        max_delta = self.acceleration_rpm_s * dt
        error = goal - self.actual_rpm
        self.actual_rpm += max(-max_delta, min(max_delta, error))
        if abs(self.actual_rpm) < 0.0001:
            self.actual_rpm = 0.0
        if self.state == "STOPPING" and self.actual_rpm == 0.0:
            self.state = "STOPPED"
