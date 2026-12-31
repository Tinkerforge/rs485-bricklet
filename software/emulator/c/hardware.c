#include "sim.h"
#include "sim_rs485.h"

#include <string.h>

#include "configs/config.h"
#include "configs/config_rs485.h"

#include "xmc_gpio.h"

#include "communication.h"
#include "modbus.h"
#include "rs485.h"

SimRS485 sim_rs485;

RS485 rs485;

bool timer_us_elapsed_since_last_timer_reset(const uint32_t us) {
	(void)us;
	return true;
}

static bool sim_is_modbus(void) {
	return (rs485.mode == MODE_MODBUS_MASTER_RTU) || (rs485.mode == MODE_MODBUS_SLAVE_RTU);
}

void rs485_init_buffer(RS485 *rs485) {
	memset(rs485->buffer, 0, RS485_BUFFER_SIZE);

	ringbuffer_init(&rs485->ringbuffer_rx, rs485->buffer_size_rx, &rs485->buffer[0]);
	ringbuffer_init(&rs485->ringbuffer_tx, RS485_BUFFER_SIZE - rs485->buffer_size_rx, &rs485->buffer[rs485->buffer_size_rx]);
}

void rs485_apply_configuration(RS485 *rs485) {
	rs485_init_buffer(rs485);

	if(sim_is_modbus()) {
		modbus_init(rs485);
	}
}

void rs485_init(RS485 *rs485) {
	rs485->mode                          = MODE_RS485;
	rs485->baudrate                      = 115200;
	rs485->parity                        = PARITY_NONE;
	rs485->wordlength                    = WORDLENGTH_8;
	rs485->stopbits                      = STOPBITS_1;
	rs485->duplex                        = DUPLEX_HALF;
	rs485->duplex_shift_setting          = 0x1;
	rs485->modbus_slave_address          = MODBUS_DEFAULT_SLAVE_ADDRESS;
	rs485->modbus_master_request_timeout = MODBUS_DEFAULT_MASTER_REQUEST_TIMEOUT;
	rs485->buffer_size_rx                = RS485_BUFFER_SIZE/2;
	rs485->yellow_led_state.config       = COMMUNICATION_LED_CONFIG_SHOW_COMMUNICATION;
	rs485->red_led_state.config          = LED_FLICKER_CONFIG_EXTERNAL;

	rs485_init_buffer(rs485);
}

void rs485_tick(RS485 *rs485) {
	if(!sim_is_modbus()) {
		return;
	}

	if((rs485->modbus_rtu.state_wire == MODBUS_RTU_WIRE_STATE_TX) && !rs485->modbus_rtu.tx_done) {
		uint8_t data;
		sim_rs485.tx_length = 0;
		while(ringbuffer_get(&rs485->ringbuffer_tx, &data)) {
			if(sim_rs485.tx_length < sizeof(sim_rs485.tx)) {
				sim_rs485.tx[sim_rs485.tx_length++] = data;
			}
		}
		rs485->modbus_rtu.tx_done = true;
	}

	for(uint16_t i = 0; i < sim_rs485.rx_length; i++) {
		ringbuffer_add(&rs485->ringbuffer_rx, sim_rs485.rx[i]);
	}
	sim_rs485.rx_length = 0;

	modbus_update_rtu_wire_state_machine(rs485);
}

// Same order as in main.c

void sim_init(void) {
	communication_init();
	rs485_init(&rs485);
}

void sim_tick(void) {
	rs485_tick(&rs485);
	communication_tick();
}

uint8_t sim_get_mode(void) {
	return rs485.mode;
}
