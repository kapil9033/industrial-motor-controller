#!/usr/bin/env python3
"""OFFLINE motion-control UI. Never connects to a real motor or serial port."""
import tkinter as tk
from tkinter import ttk
try:
    from .motion_model import MotionModel
except ImportError:
    from motion_model import MotionModel

class MotionDemo(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Motor Controller — OFFLINE Simulator")
        self.geometry("510x410")
        self.model = MotionModel()
        self.desired = tk.DoubleVar(value=100)
        self.actual = tk.StringVar(value="0.0 RPM")
        self.state_label = tk.StringVar(value="STOPPED")
        self.configure(padx=20, pady=15)
        ttk.Label(self, text="OFFLINE SIMULATION — NOT CONNECTED TO HARDWARE",
                  foreground="#b45309").pack(pady=8)
        ttk.Label(self, text="DB42S02 First Motion — UI Concept",
                  font=("Arial", 16, "bold")).pack(pady=8)
        ttk.Label(self, text="Requested speed magnitude (RPM)").pack()
        ttk.Scale(self, from_=0, to=500, variable=self.desired, orient="horizontal").pack(fill="x")
        ttk.Label(self, textvariable=self.desired).pack()
        actions = ttk.Frame(self)
        actions.pack(pady=15)
        ttk.Button(actions, text="Forward", command=lambda:self.command(1)).grid(row=0,column=0,padx=5)
        ttk.Button(actions, text="Stop / Ramp Down", command=self.model.stop).grid(row=0,column=1,padx=5)
        ttk.Button(actions, text="Reverse", command=lambda:self.command(-1)).grid(row=0,column=2,padx=5)
        ttk.Label(self, text="Simulated actual speed").pack(pady=(12,0))
        ttk.Label(self, textvariable=self.actual, font=("Arial", 20)).pack()
        ttk.Label(self, textvariable=self.state_label).pack()
        ttk.Button(self, text="Simulated FAULT", command=self.model.trip).pack(pady=(15,4))
        ttk.Button(self, text="Clear fault (at zero speed)", command=self.model.clear_fault).pack()
        ttk.Label(self, text="Stop and reach 0 RPM before reversing.\n"
                  "This program cannot start, stop or protect a physical motor.",
                  justify="center").pack(pady=15)
        self.after(50, self.tick)

    def command(self, sign):
        self.model.command_speed(sign * self.desired.get())

    def tick(self):
        self.model.step(0.05)
        self.actual.set(f"{self.model.actual_rpm:+.1f} RPM")
        self.state_label.set(self.model.state)
        self.after(50, self.tick)

if __name__ == "__main__":
    MotionDemo().mainloop()
