import tkinter as tk
import socket

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

def send_ai():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    val = entry.get()
    message = f"AI:{val}"
    sock.sendto(message.encode(), (UDP_IP, UDP_PORT))
    label_val.config(text=f"AI: {val}")

root = tk.Tk()
root.title("AI Simulator")

label = tk.Label(root, text="AI Co-pilot Text")
label.pack()

entry = tk.Entry(root, width=50)
entry.pack()

button = tk.Button(root, text="Send", command=send_ai)
button.pack()

label_val = tk.Label(root, text="AI: System nominal.")
label_val.pack()

root.mainloop()
