#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "pico/time.h"

// Pines utilizados
#define LED_SIGNAL 15
#define LED_WAIT   14
#define BUTTON     16

// Estados del juego
#define STATE_WAITING 0
#define STATE_READY   1
#define STATE_DONE    2

// Variables para controlar el juego
volatile int state = STATE_DONE;
volatile uint64_t start_us = 0;
volatile uint64_t reaction_us = 0;

volatile bool result_ready = false;
volatile bool false_start = false;
volatile uint64_t last_irq_us = 0;

int round_number = 0;
alarm_id_t alarm_id;

// Esta función se ejecuta cuando aparece la señal verde
int64_t show_signal(alarm_id_t id, void *user_data) {
    gpio_put(LED_SIGNAL, 1);
    gpio_put(LED_WAIT, 0);

    // Se guarda el tiempo en que se encendió el LED de señal
    start_us = time_us_64();
    state = STATE_READY;

    return 0;
}

// Inicia una nueva ronda del juego
void schedule_round() {
    round_number++;

    gpio_put(LED_SIGNAL, 0);
    gpio_put(LED_WAIT, 1);

    result_ready = false;
    false_start = false;
    state = STATE_WAITING;

    // Tiempo de espera aleatorio entre 1 y 10 segundos
    uint32_t delay_ms = 1000 + (get_rand_32() % 9001);

    printf("\n===============================\n");
    printf("Round %d\n", round_number);
    printf("Espera la señal visual. No presiones antes.\n");
    printf("Delay aleatorio: %lu ms\n", delay_ms);
    printf("=================================\n");

    // Se programa la alarma para que se ejecute una sola vez
    alarm_id = add_alarm_in_ms(delay_ms, show_signal, NULL, true);
}

// Interrupción que detecta cuando se presiona el botón
void button_irq(uint gpio, uint32_t events) {
    uint64_t now = time_us_64();

    // Evita registrar varias señales seguidas por rebote del botón
    if ((now - last_irq_us) < 80000) {
        return;
    }
    last_irq_us = now;

    // Si se presiona después de que aparece la señal, calcula la reacción
    if (state == STATE_READY) {
        reaction_us = now - start_us;
        gpio_put(LED_SIGNAL, 0);

        result_ready = true;
        state = STATE_DONE;
    }
    // Si se presiona antes de la señal, se considera salida en falso
    else if (state == STATE_WAITING) {
        cancel_alarm(alarm_id);

        false_start = true;
        result_ready = true;
        state = STATE_DONE;
    }
}

int main() {
    // Inicialización de la comunicación
    stdio_init_all();

    // Configuración del LED de señal
    gpio_init(LED_SIGNAL);
    gpio_set_dir(LED_SIGNAL, GPIO_OUT);
    gpio_put(LED_SIGNAL, 0);

    // Configuración del LED de espera
    gpio_init(LED_WAIT);
    gpio_set_dir(LED_WAIT, GPIO_OUT);
    gpio_put(LED_WAIT, 0);

    // Configuración del botón como entrada con resistencia pull-up
    gpio_init(BUTTON);
    gpio_set_dir(BUTTON, GPIO_IN);
    gpio_pull_up(BUTTON);

    // Activar interrupción cuando se presiona el botón
    gpio_set_irq_enabled_with_callback(
        BUTTON,
        GPIO_IRQ_EDGE_FALL,
        true,
        &button_irq
    );

    printf("JUEGO DE LOS REFLEJOS\n");

    // Comenzar la primera ronda
    schedule_round();

    // Ciclo principal del programa
    while (true) {
        if (result_ready) {
            if (false_start) {
                printf("SALIDA EN FALSO: presionaste antes de la senal\n");
            }
            else {
                // Convertir el tiempo de microsegundos a milisegundos
                uint64_t reaction_ms = reaction_us / 1000;
                printf("Tiempo de reaccion: %llu ms\n", reaction_ms);
            }

            // Pausa antes de iniciar la siguiente ronda
            sleep_ms(1800);

            // Esperar a que el botón se suelte
            while (gpio_get(BUTTON) == 0) {
                sleep_ms(10);
            }

            // Preparar una nueva ronda
            schedule_round();
        }

        sleep_ms(20);
    }
}
