import tkinter as tk
import socket

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

def send_temp(val):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    message = f"TEMP:{val}"
    sock.sendto(message.encode(), (UDP_IP, UDP_PORT))
    label_val.config(text=f"TEMP: {val}")

root = tk.Tk()
root.title("Temperature Simulator")

label = tk.Label(root, text="Temperature (C)")
label.pack()

scale = tk.Scale(root, from_=0, to=120, orient=tk.HORIZONTAL, length=300, command=send_temp)
scale.pack()

label_val = tk.Label(root, text="TEMP: 0")
label_val.pack()

root.mainloop()
