import tkinter as tk
import socket

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

def send_doors():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    mask = (var_lf.get() << 3) | (var_rf.get() << 2) | (var_lr.get() << 1) | var_rr.get()
    mask_str = bin(mask)[2:].zfill(4)
    message = f"DOORS:{mask_str}"
    sock.sendto(message.encode(), (UDP_IP, UDP_PORT))
    label_val.config(text=f"DOORS: {mask_str}")

root = tk.Tk()
root.title("Doors Simulator")

var_lf = tk.IntVar()
var_rf = tk.IntVar()
var_lr = tk.IntVar()
var_rr = tk.IntVar()

tk.Checkbutton(root, text="Left Front", variable=var_lf, command=send_doors).pack()
tk.Checkbutton(root, text="Right Front", variable=var_rf, command=send_doors).pack()
tk.Checkbutton(root, text="Left Rear", variable=var_lr, command=send_doors).pack()
tk.Checkbutton(root, text="Right Rear", variable=var_rr, command=send_doors).pack()

label_val = tk.Label(root, text="DOORS: 0000")
label_val.pack()

root.mainloop()
