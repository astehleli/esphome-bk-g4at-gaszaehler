"""ESPHome-Component fuer den Honeywell/Elster BK-G4AT Gaszaehler (UART, M-Bus-Telegramm).

Konfiguration siehe README.md bzw. docs/setup.md.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor, text_sensor, time, uart
from esphome.const import CONF_ID, CONF_TIME_ID, CONF_UART_ID

CODEOWNERS = []
DEPENDENCIES = ["uart"]
AUTO_LOAD = ["sensor", "text_sensor"]

CONF_VOLUME_SENSOR = "volume_sensor"
CONF_DAILY_SENSOR = "daily_sensor"
CONF_YEARLY_SENSOR = "yearly_sensor"
CONF_LAST_UPDATE_TEXT_SENSOR = "last_update_text_sensor"
CONF_YEAR_START_2026 = "year_start_2026"
CONF_POLL_INTERVAL = "poll_interval"
CONF_RESPONSE_TIMEOUT = "response_timeout"

bk_g4at_mbus_ns = cg.esphome_ns.namespace("bk_g4at_mbus")
BKG4ATMbus = bk_g4at_mbus_ns.class_("BKG4ATMbus", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(BKG4ATMbus),
        cv.Required(CONF_UART_ID): cv.use_id(uart.UARTComponent),
        cv.Required(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
        cv.Optional(CONF_VOLUME_SENSOR): cv.use_id(sensor.Sensor),
        cv.Optional(CONF_DAILY_SENSOR): cv.use_id(sensor.Sensor),
        cv.Optional(CONF_YEARLY_SENSOR): cv.use_id(sensor.Sensor),
        cv.Optional(CONF_LAST_UPDATE_TEXT_SENSOR): cv.use_id(text_sensor.TextSensor),
        cv.Optional(CONF_YEAR_START_2026, default=0.0): cv.float_,
        cv.Optional(
            CONF_POLL_INTERVAL, default="60s"
        ): cv.positive_time_period_milliseconds,
        cv.Optional(
            CONF_RESPONSE_TIMEOUT, default="500ms"
        ): cv.positive_time_period_milliseconds,
    }
).extend(cv.COMPONENT_SCHEMA)


async def _get_or_null(config, key):
    if key in config:
        return await cg.get_variable(config[key])
    return cg.nullptr


async def to_code(config):
    uart_var = await cg.get_variable(config[CONF_UART_ID])
    time_var = await cg.get_variable(config[CONF_TIME_ID])

    var = cg.new_Pvariable(config[CONF_ID], uart_var, time_var)
    await cg.register_component(var, config)

    vol = await _get_or_null(config, CONF_VOLUME_SENSOR)
    daily = await _get_or_null(config, CONF_DAILY_SENSOR)
    yearly = await _get_or_null(config, CONF_YEARLY_SENSOR)
    cg.add(var.set_sensors(vol, daily, yearly))

    if CONF_LAST_UPDATE_TEXT_SENSOR in config:
        ts = await cg.get_variable(config[CONF_LAST_UPDATE_TEXT_SENSOR])
        cg.add(var.set_update_text_sensor(ts))

    cg.add(var.set_year_start_2026(config[CONF_YEAR_START_2026]))
    cg.add(var.set_poll_interval_ms(config[CONF_POLL_INTERVAL]))
    cg.add(var.set_response_timeout_ms(config[CONF_RESPONSE_TIMEOUT]))
