
import tkinter as tk

def create_speed_control(parent):

    speed = tk.IntVar(value=50)

    frame = tk.LabelFrame(
        parent,
        text="Speed Control",
        padx=10,
        pady=10
    )

    frame.pack(fill="x", padx=15, pady=10)

    label = tk.Label(frame, text="Speed: 50")
    label.pack()

    def update(value):
        label.config(text=f"Speed: {speed.get()}")

    slider = tk.Scale(
        frame,
        from_=1,
        to=100,
        orient="horizontal",
        variable=speed,
        command=update
    )

    slider.pack(fill="x")

    return speed