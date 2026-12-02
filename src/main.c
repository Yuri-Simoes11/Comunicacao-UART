/*
 * Adaptado para NXP FRDM-KL25Z usando Interrupt-Driven UART API
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/net_buf.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/random/random.h>

/* 
 * Usa a UART padrão do console/OpenSDA (uart0).
 * Nota: Certifique-se de ajustar o prj.conf conforme as instruções abaixo
 * para evitar conflito com os logs na mesma serial.
 */
#define UART_DEVICE_NODE DT_CHOSEN(zephyr_shell_uart)

#define LOOP_ITER_MAX_TX 4
#define MAX_TX_LEN       32
#define RX_CHUNK_LEN     32

/* Pool maior para suportar rajadas sem bloqueio */
NET_BUF_POOL_DEFINE(tx_pool, 8, MAX_TX_LEN, 0, NULL);

static K_FIFO_DEFINE(tx_queue);
static struct net_buf *tx_pending_buffer;

static uint8_t rx_buffer[RX_CHUNK_LEN];
static size_t rx_pos;

static const struct device *const uart_dev = DEVICE_DT_GET(UART_DEVICE_NODE);

LOG_MODULE_REGISTER(sample, LOG_LEVEL_INF);

/*
 * Callback de Interrupção (substitui o uart_callback assíncrono)
 */
static void uart_isr_callback(const struct device *dev, void *user_data)
{
	uint8_t c;

	if (!uart_irq_update(dev)) {
		return;
	}

	/* 1. Tratamento de Recepção (RX) */
	if (uart_irq_rx_ready(dev) > 0) {
		while (uart_fifo_read(dev, &c, 1) == 1) {
			if (rx_pos < RX_CHUNK_LEN) {
				rx_buffer[rx_pos++] = c;
			}

			/* Exibe o bloco quando encher ou receber quebra de linha */
			if (c == '\n' || c == '\r' || rx_pos >= RX_CHUNK_LEN) {
				if (rx_pos > 0) {
					LOG_HEXDUMP_INF(rx_buffer, rx_pos, "RX_RDY");
					rx_pos = 0;
				}
			}
		}
	}

	/* 2. Tratamento de Transmissão (TX) */
	if (uart_irq_tx_ready(dev) > 0) {
		/* Se não há buffer ativo, tenta pegar o próximo da fila */
		if (tx_pending_buffer == NULL) {
			tx_pending_buffer = k_fifo_get(&tx_queue, K_NO_WAIT);
			if (tx_pending_buffer == NULL) {
				/* Fila vazia: desabilita interrupção de TX para não travar a CPU */
				uart_irq_tx_disable(dev);
				return;
			}
		}

		/* Envia o máximo de bytes que couber na FIFO de hardware */
		int sent = uart_fifo_fill(dev, tx_pending_buffer->data, tx_pending_buffer->len);
		if (sent > 0) {
			net_buf_pull(tx_pending_buffer, sent);
		}

		/* Se o pacote atual terminou de ser enviado, libera o buffer */
		if (tx_pending_buffer->len == 0) {
			net_buf_unref(tx_pending_buffer);
			tx_pending_buffer = NULL;

			/* Se não houver mais nada na fila, desliga a interrupção de TX */
			if (k_fifo_is_empty(&tx_queue)) {
				uart_irq_tx_disable(dev);
			}
		}
	}
}

int main(void)
{
	bool rx_enabled = false;
	struct net_buf *tx_buf;
	int loop_counter = 0;
	uint8_t num_tx;
	int tx_len;
	int rc;

	if (!device_is_ready(uart_dev)) {
		printk("Erro: Dispositivo UART nao esta pronto!\n");
		return 0;
	}

	/* Registra o callback de interrupção (suportado pela FRDM-KL25Z) */
	rc = uart_irq_callback_user_data_set(uart_dev, uart_isr_callback, NULL);
	if (rc < 0) {
		printk("Erro ao registrar callback UART: %d\n", rc);
		return 0;
	}

	while (1) {
		/* Gera entre 1 e 4 pacotes por iteração */
		num_tx = (sys_rand32_get() % LOOP_ITER_MAX_TX) + 1;
		LOG_INF("Loop %d: Sending %d packets", loop_counter, num_tx);

		for (int i = 0; i < num_tx; i++) {
			tx_buf = net_buf_alloc(&tx_pool, K_NO_WAIT);
			if (tx_buf == NULL) {
				LOG_ERR("Pool de TX sem memoria livre!");
				break;
			}

			tx_len = snprintk(tx_buf->data, net_buf_tailroom(tx_buf),
					  "Loop %d: Packet: %d\r\n", loop_counter, i);
			net_buf_add(tx_buf, tx_len);

			/* Enfileira o pacote e dispara a interrupção de TX */
			k_fifo_put(&tx_queue, tx_buf);
			uart_irq_tx_enable(uart_dev);
		}

		/* Alterna o estado de RX a cada ciclo de 5s (conforme amostra original) */
		if (rx_enabled) {
			uart_irq_rx_disable(uart_dev);
			rx_pos = 0;
		} else {
			uart_irq_rx_enable(uart_dev);
		}
		rx_enabled = !rx_enabled;
		LOG_INF("RX is now %s", rx_enabled ? "enabled" : "disabled");

		loop_counter += 1;

		/* Aguarda 5 segundos até a próxima rajada */
		k_sleep(K_SECONDS(5));
	}

	return 0;
}