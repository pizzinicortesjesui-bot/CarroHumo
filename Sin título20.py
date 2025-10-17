# -*- coding: utf-8 -*-
"""
INTERFAZ VISUAL - MONITOR DE HUMO (Raspberry Pi Pico W)
Autor: Kelly / JJ
"""

import tkinter as tk
import threading
import requests
import time

# ========= CONFIGURACIÓN =========
IP_PICO = "192.168.100.20"  # Cambia esta IP por la IP real de tu Pico W
URL_HUMO = f"http://{IP_PICO}/humo"
INTERVALO = 2  # segundos entre lecturas
UMBRAL_HUMO = 3500  # igual que en el código del Pico o Arduino


# ========= FUNCIONES =========
def actualizar_estado():
    """Consulta al Pico W y actualiza los valores en pantalla"""
    while True:
        try:
            r = requests.get(URL_HUMO, timeout=3)
            if r.status_code == 200:
                datos = r.json()
                valor = datos.get("valor", 0)

                # Actualiza los valores en la interfaz
                valor_label.config(text=f"{valor}")
                conexion_label.config(text="🟢 Conectado", fg="lightgreen")

                if valor > UMBRAL_HUMO:
                    estado_label.config(text="💨 Humo Detectado 💨", fg="red")
                    canvas.itemconfig(circle, fill="red")
                else:
                    estado_label.config(text="Sin humo", fg="lightgreen")
                    canvas.itemconfig(circle, fill="green")
            else:
                conexion_label.config(text="Error HTTP", fg="red")

        except Exception:
            conexion_label.config(text="🟠 Desconectado", fg="orange")
            estado_label.config(text="Sin conexión...", fg="gray")
            valor_label.config(text="---")
            canvas.itemconfig(circle, fill="gray")

        time.sleep(INTERVALO)


def salir():
    root.destroy()


# ========= INTERFAZ =========
root = tk.Tk()
root.title("Monitor de Humo - Pico W")
root.geometry("420x350")
root.configure(bg="#1c1c1c")
root.resizable(False, False)

# Marco principal
frame = tk.Frame(root, bg="#2b2b2b", bd=3, relief="ridge")
frame.place(relx=0.5, rely=0.5, anchor="center", width=380, height=300)

# Título
titulo = tk.Label(frame, text="MONITOR DE HUMO", font=("Arial", 18, "bold"),
                  fg="white", bg="#2b2b2b")
titulo.pack(pady=10)

# Indicador circular
canvas = tk.Canvas(frame, width=80, height=80, bg="#2b2b2b", highlightthickness=0)
canvas.pack(pady=10)
circle = canvas.create_oval(10, 10, 70, 70, fill="gray", outline="white")

# Estado
estado_label = tk.Label(frame, text="Esperando datos...",
                        font=("Arial", 16, "bold"), fg="gray", bg="#2b2b2b")
estado_label.pack(pady=10)

# Valor
tk.Label(frame, text="Valor del sensor:", font=("Arial", 12),
         fg="white", bg="#2b2b2b").pack()
valor_label = tk.Label(frame, text="---", font=("Consolas", 16, "bold"),
                       fg="#00ffff", bg="#2b2b2b")
valor_label.pack(pady=5)

# Estado de conexión
conexion_label = tk.Label(frame, text="Conectando...", font=("Arial", 11),
                          fg="orange", bg="#2b2b2b")
conexion_label.pack(side="bottom", pady=10)

# Botón salir
boton_salir = tk.Button(root, text="Salir", command=salir,
                        bg="#ff4444", fg="white", font=("Arial", 11, "bold"),
                        activebackground="#cc0000", relief="flat", width=10)
boton_salir.place(relx=0.5, rely=0.95, anchor="s")

# ========= HILO DE LECTURA =========
threading.Thread(target=actualizar_estado, daemon=True).start()

# Ejecutar interfaz
root.mainloop()
