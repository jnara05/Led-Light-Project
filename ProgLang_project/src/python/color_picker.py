
import tkinter as tk
from tkinter import colorchooser, messagebox
import json
import os


def create_color_picker(parent):

    saved_colors = [
        "#0080FF",
        "#FF0000",
        "#00FF00",
        "#FFFF00"
    ]

    palette_file = "color_palette.json"

    selected_color = tk.StringVar(value=saved_colors[0])
    palette_index = [0]

    # Load previously saved colors
    def load_colors():
        nonlocal saved_colors

        if os.path.exists(palette_file):
            try:
                with open(palette_file, "r") as file:
                    colors = json.load(file)

                if isinstance(colors, list) and colors:
                    saved_colors = colors

            except (json.JSONDecodeError, OSError):
                print("Could not load saved palette.")

        selected_color.set(saved_colors[0])

    load_colors()

    # Palette heading
    tk.Label(
        parent,
        text="Choose a Color",
        font=("Arial", 14, "bold")
    ).pack(pady=5)

    # Selected color display
    selected_label = tk.Label(
        parent,
        textvariable=selected_color,
        font=("Arial", 11),
        width=15
    )
    selected_label.pack(pady=5)

    # Palette buttons
    palette_frame = tk.Frame(parent)
    palette_frame.pack(pady=5)

    def select_color(color):
        selected_color.set(color)

        if color in saved_colors:
            palette_index[0] = saved_colors.index(color)

    def update_palette():
        for widget in palette_frame.winfo_children():
            widget.destroy()

        for index, color in enumerate(saved_colors):
            button = tk.Button(
                palette_frame,
                bg=color,
                width=5,
                height=2,
                command=lambda c=color: select_color(c)
            )

            button.grid(
                row=index // 4,
                column=index % 4,
                padx=3,
                pady=3
            )

    # Add a new color
    def add_color():
        result = colorchooser.askcolor(
            title="Choose a New Color"
        )

        color = result[1]

        if color:
            if color not in saved_colors:
                saved_colors.append(color)

            select_color(color)
            update_palette()

    # Edit selected color
    def edit_color():
        old_color = selected_color.get()

        result = colorchooser.askcolor(
            initialcolor=old_color,
            title="Edit Selected Color"
        )

        new_color = result[1]

        if not new_color:
            return

        if old_color in saved_colors:
            index = saved_colors.index(old_color)
            saved_colors[index] = new_color
            palette_index[0] = index

        select_color(new_color)
        update_palette()

    # Delete selected color
    def delete_color():
        color = selected_color.get()

        if len(saved_colors) <= 1:
            messagebox.showwarning(
                "Cannot Delete",
                "You must keep at least one color in your palette."
            )
            return

        if color not in saved_colors:
            return

        confirm = messagebox.askyesno(
            "Delete Color",
            f"Delete {color} from your palette?"
        )

        if confirm:
            saved_colors.remove(color)

            palette_index[0] = 0
            select_color(saved_colors[0])

            update_palette()

    # Save palette to JSON
    def save_palette():
        try:
            with open(palette_file, "w") as file:
                json.dump(saved_colors, file, indent=4)

            messagebox.showinfo(
                "Palette Saved",
                "Your color palette has been saved!"
            )

        except OSError:
            messagebox.showerror(
                "Save Error",
                "Could not save your color palette."
            )

    # Palette management buttons
    controls_frame = tk.Frame(parent)
    controls_frame.pack(pady=10)

    tk.Button(
        controls_frame,
        text="Add Color",
        command=add_color
    ).grid(row=0, column=0, padx=4, pady=4)

    tk.Button(
        controls_frame,
        text="Edit Color",
        command=edit_color
    ).grid(row=0, column=1, padx=4, pady=4)

    tk.Button(
        controls_frame,
        text="Delete Color",
        command=delete_color
    ).grid(row=1, column=0, padx=4, pady=4)

    tk.Button(
        controls_frame,
        text="Save Palette",
        command=save_palette
    ).grid(row=1, column=1, padx=4, pady=4)

    # Cycle to the next palette color
    def next_palette_color():
        if not saved_colors:
            return selected_color.get()

        palette_index[0] = (
            palette_index[0] + 1
        ) % len(saved_colors)

        color = saved_colors[palette_index[0]]
        select_color(color)

        return color

    update_palette()

    return selected_color, next_palette_color