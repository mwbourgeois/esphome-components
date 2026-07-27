from esphome.components import text_sensor
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.core import coroutine

from ...mitsubishi_itp import (
    CONF_MITSUBISHI_ITP_ID,
    mitsubishi_itp_ns,
    require_function_codes_enabled,
    sensors_to_code,
    sensors_to_config_schema,
)

CONF_THERMOSTAT_BATTERY = "thermostat_battery"

CONF_ERROR_CODE = "error_code"

CONF_FUNCTION_CODES = "function_codes"

ActualFanSensor = mitsubishi_itp_ns.class_("ActualFanSensor", text_sensor.TextSensor)
ErrorCodeSensor = mitsubishi_itp_ns.class_("ErrorCodeSensor", text_sensor.TextSensor)
ThermostatBatterySensor = mitsubishi_itp_ns.class_(
    "ThermostatBatterySensor", text_sensor.TextSensor
)
FunctionCodesSensor = mitsubishi_itp_ns.class_(
    "FunctionCodesSensor", text_sensor.TextSensor
)

# TODO Storing the registration function here seems weird, but I can't figure out how to determine schema type later
SENSORS = dict[str, cv.Schema](
    {
        "actual_fan": text_sensor.text_sensor_schema(
            ActualFanSensor,
            icon="mdi:fan",
        ),
        CONF_ERROR_CODE: text_sensor.text_sensor_schema(
            ErrorCodeSensor, icon="mdi:alert-circle-outline"
        ),
        CONF_THERMOSTAT_BATTERY: text_sensor.text_sensor_schema(
            ThermostatBatterySensor,
            icon="mdi:battery",
        ),
        CONF_FUNCTION_CODES: text_sensor.text_sensor_schema(
            FunctionCodesSensor,
            icon="mdi:tune",
            entity_category="diagnostic",
        ),
    }
)

CONFIG_SCHEMA = sensors_to_config_schema(SENSORS)


def _final_validate(config):
    # The function_codes text_sensor requires the parent climate's
    # `function_codes: true` flag (which compiles in the read machinery).
    if CONF_FUNCTION_CODES in config:
        require_function_codes_enabled("text_sensor")(config[CONF_MITSUBISHI_ITP_ID])
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


@coroutine
async def to_code(config):
    await sensors_to_code(config, SENSORS, text_sensor.register_text_sensor)
