import tkinter as tk
import socket

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

def send_gear():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    val = var.get()
    message = f"GEAR:{val}"
    sock.sendto(message.encode(), (UDP_IP, UDP_PORT))
    label_val.config(text=f"GEAR: {val}")

root = tk.Tk()
root.title("Gear Simulator")

var = tk.StringVar(value="P")

for gear in ['P', 'R', 'N', 'D']:
    tk.Radiobutton(root, text=gear, variable=var, value=gear, command=send_gear).pack()

label_val = tk.Label(root, text="GEAR: P")
label_val.pack()

root.mainloop()
