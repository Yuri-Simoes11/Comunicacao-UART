/*
 * Copyright (c) 2022 Libre Solar Technologies GmbH
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/ring_buffer.h>

#include <string.h>

/* change this to any other UART peripheral if desired */
#define UART_DEVICE_NODE DT_CHOSEN(zephyr_shell_uart)

/* Tamanho total do buffer circular intermediário da ISR */
#define RING_BUF_SIZE 256
/* Tamanho inicial da alocação dinâmica (cresce sob demanda) */
#define INITIAL_MSG_CAP 16

RING_BUF_DECLARE(uart_ringbuf, RING_BUF_SIZE);
K_SEM_DEFINE(uart_rx_sem, 0, 1);

static const struct device *const uart_dev = DEVICE_DT_GET(UART_DEVICE_NODE);

/*
 * Lê os caracteres da UART na ISR e os deposita no ring buffer (ISR-safe)
 */
void serial_cb(const struct device *dev, void *user_data)
{
	uint8_t c;

	uart_irq_update(uart_dev);

	if (uart_irq_rx_ready(uart_dev) <= 0) {
		return;
	}

	/* Lê até esvaziar a FIFO de hardware */
	while (uart_fifo_read(uart_dev, &c, 1) == 1) {
		/* Insere byte no ring buffer; descarta se estiver cheio */
		ring_buf_put(&uart_ringbuf, &c, 1);
	}

	/* Sinaliza ao main que há dados prontos para leitura */
	k_sem_give(&uart_rx_sem);
}

/*
 * Print a null-terminated string character by character to the UART interface
 */
void print_uart(const char *buf)
{
	int msg_len = strlen(buf);

	for (int i = 0; i < msg_len; i++) {
		uart_poll_out(uart_dev, buf[i]);
	}
}

int main(void)
{
	if (!device_is_ready(uart_dev)) {
		printk("UART device not found!");
		return 0;
	}

	/* configure interrupt and callback to receive data */
	int ret = uart_irq_callback_user_data_set(uart_dev, serial_cb, NULL);

	if (ret < 0) {
		if (ret == -ENOTSUP) {
			printk("Interrupt-driven UART API support not enabled\n");
		} else if (ret == -ENOSYS) {
			printk("UART device does not support interrupt-driven API\n");
		} else {
			printk("Error setting UART callback: %d\n", ret);
		}
		return 0;
	}
	uart_irq_rx_enable(uart_dev);

	print_uart("Hello! I'm your dynamic echo bot.\r\n");
	print_uart("Tell me something of any length and press enter:\r\n");

	size_t capacity = INITIAL_MSG_CAP;
	size_t len = 0;
	char *dyn_buf = k_malloc(capacity);

	if (dyn_buf == NULL) {
		printk("Erro: falha ao alocar memoria inicial\n");
		return 0;
	}

	uint8_t c;

	while (1) {
		/* Aguarda a interrupção avisar que chegaram bytes */
		k_sem_take(&uart_rx_sem, K_FOREVER);

		/* Consome todos os bytes disponíveis no ring buffer */
		while (ring_buf_get(&uart_ringbuf, &c, 1) == 1) {
			if (c == '\n' || c == '\r') {
				if (len > 0) {
					dyn_buf[len] = '\0';

					print_uart("Echo: ");
					print_uart(dyn_buf);
					print_uart("\r\n");

					/* Libera a mensagem atual e reinicia para a próxima */
					k_free(dyn_buf);
					capacity = INITIAL_MSG_CAP;
					len = 0;
					dyn_buf = k_malloc(capacity);

					if (dyn_buf == NULL) {
						printk("Erro: sem memoria na heap\n");
						return 0;
					}
				}
			} else {
				/* Se atingir a capacidade atual (reservando 1 byte para '\0'), dobra o buffer */
				if (len + 1 >= capacity) {
					size_t new_capacity = capacity * 2;
					char *new_buf = k_malloc(new_capacity);

					if (new_buf == NULL) {
						printk("Erro: limite da heap atingido (%zu bytes)\n", len);
						continue;
					}

					memcpy(new_buf, dyn_buf, len);
					k_free(dyn_buf);

					dyn_buf = new_buf;
					capacity = new_capacity;
				}

				dyn_buf[len++] = c;
			}
		}
	}

	return 0;
}