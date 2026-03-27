import tkinter as tk
import socket
import time
import threading

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

class SpeedSimulator:
    def __init__(self):
        self.rpm = 0.0
        self.throttle_pressed = False
        self.brake_pressed = False
        self.running = True

        self.root = tk.Tk()
        self.root.title("Pedal Button Simulator")
        self.root.geometry("400x300")

        # Instructions
        tk.Label(self.root, text="Click and HOLD the buttons to accelerate/brake", font=("Arial", 10, "italic")).pack(pady=10)

        # Main frame for buttons
        btn_frame = tk.Frame(self.root)
        btn_frame.pack(expand=True)

        # Brake Button
        self.btn_brake = tk.Button(btn_frame, text="BRAKE", width=10, height=5, bg="red", fg="white", font=("Arial", 12, "bold"))
        self.btn_brake.pack(side=tk.LEFT, padx=20)
        self.btn_brake.bind("<ButtonPress-1>", self.on_brake_press)
        self.btn_brake.bind("<ButtonRelease-1>", self.on_brake_release)

        # Throttle Button
        self.btn_throttle = tk.Button(btn_frame, text="THROTTLE", width=10, height=5, bg="green", fg="white", font=("Arial", 12, "bold"))
        self.btn_throttle.pack(side=tk.RIGHT, padx=20)
        self.btn_throttle.bind("<ButtonPress-1>", self.on_throttle_press)
        self.btn_throttle.bind("<ButtonRelease-1>", self.on_throttle_release)

        self.label_rpm = tk.Label(self.root, text="RPM: 0", font=("Arial", 16, "bold"))
        self.label_rpm.pack(pady=10)

        self.label_speed = tk.Label(self.root, text="0.0 Km/h", font=("Arial", 24, "bold"), fg="blue")
        self.label_speed.pack(pady=10)

        # Start physics thread
        self.physics_thread = threading.Thread(target=self.physics_loop, daemon=True)
        self.physics_thread.start()

        self.root.protocol("WM_DELETE_WINDOW", self.on_close)
        self.root.mainloop()

    def on_throttle_press(self, event):
        self.throttle_pressed = True

    def on_throttle_release(self, event):
        self.throttle_pressed = False

    def on_brake_press(self, event):
        self.brake_pressed = True

    def on_brake_release(self, event):
        self.brake_pressed = False

    def physics_loop(self):
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        last_time = time.time()
        
        # Constants for Speed Formula
        PI = 3.1415926535
        D = 600.0   # Wheel diameter in mm
        G = 9.0     # Gear ratio

        while self.running:
            current_time = time.time()
            dt = current_time - last_time
            last_time = current_time

            # Physics parameters
            accel_rate = 1800.0  # RPM/s when throttle is held
            brake_rate = 3500.0  # RPM/s when brake is held
            friction = 250.0     # Natural deceleration

            change = -friction * dt
            if self.throttle_pressed:
                change += accel_rate * dt
            if self.brake_pressed:
                change -= brake_rate * dt

            self.rpm += change
            
            if self.rpm < 0:
                self.rpm = 0
            if self.rpm > 8000:
                self.rpm = 8000

            # Calculate Speed in Km/h
            # v = (RPM * PI * D * 60) / (G * 1,000,000)
            speed_kmh = (self.rpm * PI * D * 60.0) / (G * 1000000.0)

            # Send to HUD
            message = f"RPM:{int(self.rpm)}"
            try:
                sock.sendto(message.encode(), (UDP_IP, UDP_PORT))
            except:
                pass

            # Update UI
            try:
                self.label_rpm.config(text=f"RPM: {int(self.rpm)}")
                self.label_speed.config(text=f"{speed_kmh:.1f} Km/h")
            except:
                break

            time.sleep(0.016) # ~60Hz update

    def on_close(self):
        self.running = False
        self.root.destroy()

if __name__ == "__main__":
    SpeedSimulator()
