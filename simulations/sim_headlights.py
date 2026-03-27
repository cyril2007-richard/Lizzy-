import tkinter as tk
import socket

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

class HeadlightSimulator:
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("Vehicle Light Control")
        self.root.geometry("350x350")

        tk.Label(self.root, text="Light & Signal Controls", font=("Arial", 14, "bold")).pack(pady=10)

        # Headlights
        tk.Label(self.root, text="Main Lights").pack()
        frame_main = tk.Frame(self.root)
        frame_main.pack(pady=5)
        tk.Button(frame_main, text="OFF", width=10, command=lambda: self.send("HEADLIGHTS:OFF")).pack(side=tk.LEFT, padx=2)
        tk.Button(frame_main, text="ON", width=10, bg="cyan", command=lambda: self.send("HEADLIGHTS:BOTH")).pack(side=tk.LEFT, padx=2)
        tk.Button(frame_main, text="ALERT", width=10, bg="red", fg="white", command=lambda: self.send("HEADLIGHTS:ALERT")).pack(side=tk.LEFT, padx=2)

        # Turn Signals
        tk.Label(self.root, text="Turn Signals", pady=10).pack()
        frame_signals = tk.Frame(self.root)
        frame_signals.pack(pady=5)
        
        self.left_on = False
        self.right_on = False

        self.btn_left = tk.Button(frame_signals, text="LEFT ⇦", width=15, command=self.toggle_left)
        self.btn_left.pack(side=tk.LEFT, padx=5)
        
        self.btn_right = tk.Button(frame_signals, text="RIGHT ⇨", width=15, command=self.toggle_right)
        self.btn_right.pack(side=tk.LEFT, padx=5)

        self.label_status = tk.Label(self.root, text="Status: Nominal", font=("Arial", 10), pady=20)
        self.label_status.pack()

        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    def toggle_left(self):
        self.left_on = not self.left_on
        self.right_on = False
        self.update_signals()

    def toggle_right(self):
        self.right_on = not self.right_on
        self.left_on = False
        self.update_signals()

    def update_signals(self):
        state = "OFF"
        if self.left_on: state = "LEFT"
        if self.right_on: state = "RIGHT"
        
        self.btn_left.config(bg="orange" if self.left_on else "SystemButtonFace")
        self.btn_right.config(bg="orange" if self.right_on else "SystemButtonFace")
        self.send(f"HEADLIGHTS:{state}")

    def send(self, msg):
        self.sock.sendto(msg.encode(), (UDP_IP, UDP_PORT))
        self.label_status.config(text=f"Last Command: {msg}")

if __name__ == "__main__":
    sim = HeadlightSimulator()
    sim.root.mainloop()
