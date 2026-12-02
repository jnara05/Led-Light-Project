import tkinter as tk

from esp32_serial import create_serial_controls

from speed import create_speed_control
from brightness import create_brightness_control
from color_picker import create_color_picker


# =====================================
# MAIN WINDOW
# =====================================

window = tk.Tk()

window.title("Hex Color Control Panel")
window.geometry("450x900")

window.configure(bg="#252525")


# =====================================
# APPLICATION TITLE
# =====================================

title = tk.Label(
    window,
    text="Application Settings",
    font=("Arial", 22, "bold"),
    bg="#252525",
    fg="white"
)

title.pack(pady=15)


# =====================================
# CREATE CONTROLS
# =====================================

speed = create_speed_control(window)

brightness = create_brightness_control(window)

selected_color, next_palette_color = create_color_picker(window)

serial_controls = create_serial_controls(
    window,
    lambda: (speed.get(), brightness.get(), selected_color.get())
)
speed.trace_add("write", serial_controls.schedule_send)
brightness.trace_add("write", serial_controls.schedule_send)
selected_color.trace_add("write", serial_controls.schedule_send)


# =====================================
# COLOR PREVIEW
# =====================================

preview_frame = tk.LabelFrame(
    window,
    text="Color Preview",
    padx=10,
    pady=10
)

preview_frame.pack(
    fill="x",
    padx=15,
    pady=10
)

preview = tk.Label(
    preview_frame,
    text="Preview",
    width=25,
    height=4,
    bg="#0080FF"
)

preview.pack()


# =====================================
# ANIMATION SECTION
# =====================================

animation_frame = tk.LabelFrame(
    window,
    text="Speed Demonstration",
    padx=10,
    pady=10
)

animation_frame.pack(
    fill="x",
    padx=15,
    pady=10
)

canvas = tk.Canvas(
    animation_frame,
    width=380,
    height=70,
    bg="#333333",
    highlightthickness=0
)

canvas.pack()


# Create moving ball
ball = canvas.create_oval(
    10, 20, 40, 50,
    fill="#0080FF",
    outline=""
)


# =====================================
# UPDATE COLOR AND BRIGHTNESS
# =====================================

def update_preview(*args):

    color = selected_color.get()
    amount = brightness.get()

    # Convert HEX to RGB
    r = int(color[1:3], 16)
    g = int(color[3:5], 16)
    b = int(color[5:7], 16)

    # Apply brightness
    r = int(r * amount / 100)
    g = int(g * amount / 100)
    b = int(b * amount / 100)

    # Convert RGB back to HEX
    new_color = f"#{r:02X}{g:02X}{b:02X}"

    # Update color preview
    preview.config(bg=new_color)

    # Update animation ball
    canvas.itemconfig(
        ball,
        fill=new_color
    )

# Watch for changes
brightness.trace_add(
    "write",
    update_preview
)

selected_color.trace_add(
    "write",
    update_preview
)


# Initial color
update_preview()


# =====================================
# BALL MOVEMENT
# =====================================

direction = [1]


def animate():

    position = canvas.coords(ball)

    x1 = position[0]
    x2 = position[2]

    # Hit right wall
    if x2 >= 370:

        direction[0] = -1

        # Select next palette color
        next_palette_color()

    # Hit left wall
    elif x1 <= 10:

        direction[0] = 1

        # Select next palette color
        next_palette_color()

    # Speed controls movement
    movement = max(
        1,
        speed.get() / 10
    )

    canvas.move(
        ball,
        direction[0] * movement,
        0
    )

    # Repeat animation
    window.after(30, animate)


# Start animation
animate()


# =====================================
# RUN APPLICATION
# =====================================

window.mainloop()