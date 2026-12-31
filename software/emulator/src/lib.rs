use virtual_bricklet::esp_part::prelude::*;
use virtual_bricklet::meter::{Meter, Model};
use virtual_bricklet::Hardware;

extern "C" {
    fn sim_get_mode() -> u8;
}

struct Rs485 {
    meter: Meter,
    current_ma: i32,
}

impl Default for Rs485 {
    fn default() -> Self {
        Self {
            meter: Meter::new(Model::Sdm630),
            current_ma: 0,
        }
    }
}

impl Hardware for Rs485 {
    const NAME: &'static str = "rs485";
    const UID: u32 = 564_274_406; // RS485

    fn reset(&mut self) {
        self.meter.cancel_response();
    }

    fn update(&mut self, now_ms: u64) {
        self.meter
            .update(now_ms, [self.current_ma as f32 / 1000.0; 3]);
    }

    fn before_tick(&mut self, now_ms: u64) {
        self.meter.send_to_firmware(now_ms);
    }

    fn after_tick(&mut self, now_ms: u64) {
        self.meter.receive_from_firmware(now_ms);
    }

    fn input(&mut self, input: &str) {
        match set_value(input) {
            Some(("current", value)) => self.current_ma = value as i32,
            Some((name, value)) => self.meter.input(name, value),
            None => {}
        }
    }

    fn state(&self, state: State) -> State {
        self.meter.state(
            state
                .set("mode", unsafe { sim_get_mode() })
                .set("current", self.current_ma),
        )
    }
}

virtual_bricklet::export_bricklet!(Rs485);
