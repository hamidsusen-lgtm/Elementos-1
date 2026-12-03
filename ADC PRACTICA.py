# Practica ADC - Sesion 07
# Lee una señal analogica con la Raspberry Pi Pico, la convierte a voltaje y porcentaje,
# suaviza las lecturas con un promedio y activa LEDs de acuerdo con el nivel.

from machine import Pin, ADC
from time import sleep_ms

# Sensores disponibles
SENSORS = {
    "POT": 26,  # Potenciometro en GP26
    "LDR": 27,  # Fotoresistencia en GP27
}
ACTIVE_SENSOR = "POT"  # Sensor que se utiliza
INVERT = False         # True para invertir el porcentaje

# Pines del sensor y de los LEDs
sensor = ADC(Pin(SENSORS[ACTIVE_SENSOR]))
led_green = Pin(13, Pin.OUT)   # Verde: normal
led_yellow = Pin(14, Pin.OUT)  # Amarillo: advertencia
led_red = Pin(15, Pin.OUT)     # Rojo: alarma

# Ajustes de lectura
VREF = 3.3
ADC_MAX = 65535
WINDOW_SIZE = 10
WARNING = 20
ALARM = 80
SAMPLE_MS = 300

window = []  # Lista para guardar las lecturas recientes

# Lee el valor directo del ADC
def read_raw():
    return sensor.read_u16()

# Convierte la lectura a voltaje
def to_voltage(raw):
    return raw * VREF / ADC_MAX

# Convierte la lectura a porcentaje
def to_percent(raw):
    percent = raw * 100 / ADC_MAX
    if INVERT:
        percent = 100 - percent
    return max(0, min(100, percent))

# Calcula el promedio de las ultimas lecturas
def filter_avg(new_value):
    window.append(new_value)
    if len(window) > WINDOW_SIZE:
        window.pop(0)
    return sum(window) / len(window)

# Define el estado segun el porcentaje
def classify(percent):
    if percent >= ALARM:
        return "ALARM"
    elif percent >= WARNING:
        return "WARNING"
    else:
        return "NORMAL"

# Enciende el LED correspondiente
def update_outputs(state):
    led_green.value(state == "NORMAL")
    led_yellow.value(state == "WARNING")
    led_red.value(state == "ALARM")

# Muestra los datos en la consola
def print_status(raw, voltage, percent, filtered_percent, state):
    print("raw={:5d} | V={:.2f} V | {:5.1f} % | filtrado={:5.1f} % | {}".format(
        raw, voltage, percent, filtered_percent, state))

# Inicio del programa
update_outputs(None)  # Al comenzar, todos los LEDs quedan apagados
print("Monitor analogico | sensor={} (GP{}) | invertido={} | WARNING >= {} % | ALARM >= {} %".format(
    ACTIVE_SENSOR, SENSORS[ACTIVE_SENSOR], INVERT, WARNING, ALARM))

while True:
    raw = read_raw()
    filtered_raw = filter_avg(raw)

    voltage = to_voltage(raw)
    percent = to_percent(raw)
    filtered_percent = to_percent(filtered_raw)

    # Se toma el valor filtrado para definir el estado
    state = classify(filtered_percent)
    update_outputs(state)
    print_status(raw, voltage, percent, filtered_percent, state)

    sleep_ms(SAMPLE_MS)
