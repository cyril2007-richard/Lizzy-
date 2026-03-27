import tkinter as tk
import socket

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

def send_battery():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    val = scale.get()
    charging = "CHARGING" if var.get() else "BATTERY"
    message = f"BATTERY:{val}:{charging}"
    sock.sendto(message.encode(), (UDP_IP, UDP_PORT))
    label_val.config(text=f"BATTERY: {val}% ({charging})")

root = tk.Tk()
root.title("Battery Simulator")

label = tk.Label(root, text="Battery Percentage (%)")
label.pack()

scale = tk.Scale(root, from_=0, to=100, orient=tk.HORIZONTAL, length=300, command=lambda x: send_battery())
scale.pack()

var = tk.IntVar()
check = tk.Checkbutton(root, text="Charging", variable=var, command=send_battery)
check.pack()

label_val = tk.Label(root, text="BATTERY: 0% (BATTERY)")
label_val.pack()

root.mainloop()
