
import tkinter as tk

def create_brightness_control(parent):

    brightness = tk.IntVar(value=100)

    frame = tk.LabelFrame(
        parent,
        text="Brightness Control",
        padx=10,
        pady=10
    )

    frame.pack(fill="x", padx=15, pady=10)

    label = tk.Label(
        frame,
        text="Brightness: 100%"
    )
    label.pack()

    def update(value):
        label.config(
            text=f"Brightness: {brightness.get()}%"
        )

    slider = tk.Scale(
        frame,
        from_=0,
        to=100,
        orient="horizontal",
        variable=brightness,
        command=update
    )

    slider.pack(fill="x")

    return brightness