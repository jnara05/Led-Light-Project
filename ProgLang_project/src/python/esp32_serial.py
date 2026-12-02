import tkinter as tk
from typing import Callable
from urllib.parse import urlencode
from urllib.request import Request, urlopen
from urllib.error import URLError


class ESP32SerialControls:
    def __init__(
        self,
        parent: tk.Misc,
        get_settings: Callable[[], tuple[int, int, str]]
    ) -> None:
        self.window = parent.winfo_toplevel()
        self.get_settings = get_settings
        self.send_after_id = None

        frame = tk.LabelFrame(
            parent,
            text="ESP32 Wi-Fi",
            padx=10,
            pady=8
        )
        frame.pack(fill="x", padx=15, pady=8)

        self.address = tk.StringVar()
        self.status = tk.StringVar(
            value="Enter the ESP32 IP address shown in the Serial Monitor."
        )
        tk.Entry(frame, textvariable=self.address, width=18).pack(
            side="left", padx=4
        )

        self.connect_button = tk.Button(
            frame,
            text="Connect",
            command=self.test_connection
        )
        self.connect_button.pack(side="left", padx=4)

        tk.Label(
            frame,
            textvariable=self.status,
            anchor="w",
            justify="left",
            wraplength=390
        ).pack(fill="x", pady=(6, 0))

        self.window.after(100, self.poll)
        self.window.protocol("WM_DELETE_WINDOW", self.close_window)

    def test_connection(self) -> None:
        address = self.address.get().strip()
        if not address:
            self.status.set("Enter the ESP32 address first.")
            return

        try:
            with urlopen(f"http://{address}/status", timeout=2) as response:
                if response.read().decode("ascii").strip() != "OK":
                    raise URLError("Unexpected response")
        except (URLError, OSError) as error:
            self.status.set(f"Could not reach {address}: {error}")
            return

        self.status.set(f"Connected to {address}; sending settings.")
        self.window.after(200, self.schedule_send)

    def schedule_send(self, *_args) -> None:
        if self.send_after_id is not None:
            self.window.after_cancel(self.send_after_id)
        self.send_after_id = self.window.after(60, self.send_settings)

    def send_settings(self) -> None:
        self.send_after_id = None
        address = self.address.get().strip()
        if not address:
            return

        try:
            speed, brightness, color = self.get_settings()
            color = color.lstrip("#")
            body = urlencode({
                "speed": speed,
                "brightness": brightness,
                "color": color.lstrip("#").upper()
            }).encode("ascii")
            request = Request(
                f"http://{address}/set",
                data=body,
                headers={"Content-Type": "application/x-www-form-urlencoded"},
                method="POST"
            )
            with urlopen(request, timeout=2) as response:
                if response.status != 200:
                    raise URLError("ESP32 rejected settings")
        except (ValueError, URLError, OSError) as error:
            self.status.set(f"Could not send settings: {error}")

    def poll(self) -> None:
        self.window.after(100, self.poll)

    def close_window(self) -> None:
        self.window.destroy()


def create_serial_controls(
    parent: tk.Misc,
    get_settings: Callable[[], tuple[int, int, str]]
) -> ESP32SerialControls:
    return ESP32SerialControls(parent, get_settings)
