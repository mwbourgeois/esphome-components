import esphome.codegen as cg
from esphome.components import climate
import esphome.config_validation as cv
from esphome.const import CONF_ID
import esphome.final_validate as fv

CODEOWNERS = ["@Sammy1Am", "@KazWolfe"]

mitsubishi_itp_ns = cg.esphome_ns.namespace("mitsubishi_itp")
itp_packet_ns = cg.esphome_ns.namespace("itp_packet")
MitsubishiUART = mitsubishi_itp_ns.class_(
    "MitsubishiUART", cg.PollingComponent, climate.Climate
)
CONF_MITSUBISHI_ITP_ID = "mitsubishi_itp_id"

# Name of the climate-platform flag that gates the function-code feature.
# Kept here (not in climate.py) to avoid a circular import from the sub-entity
# platforms that need it for final validation.
CONF_FUNCTION_CODES = "function_codes"


def require_function_codes_enabled(entity_kind: str):
    """Final-validation helper for sub-entities (text_sensor / button) that only
    make sense when the parent climate has `function_codes: true`.

    Applied to the CONF_MITSUBISHI_ITP_ID reference, it inspects the parent
    climate's own config fragment and errors if the flag is off. This keeps the
    function-code entities from silently appearing (e.g. in Home Assistant's
    diagnostic section) on a device where the feature — and its firmware — is
    not enabled.
    """

    def validator(mitp_id):
        fconf = fv.full_config.get()
        path = fconf.get_path_for_id(mitp_id)[:-1]
        parent_config = fconf.get_config_for_path(path)
        if not parent_config.get(CONF_FUNCTION_CODES):
            raise cv.Invalid(
                f"The mitsubishi_itp {entity_kind} for function codes requires "
                f"'{CONF_FUNCTION_CODES}: true' on the climate platform. Function "
                f"codes are off by default because most equipment (e.g. wall "
                f"units) does not expose them."
            )
        return mitp_id

    return validator


def sensors_to_config_schema(sensors):
    return cv.Schema(
        {
            cv.GenerateID(CONF_MITSUBISHI_ITP_ID): cv.use_id(MitsubishiUART),
        }
    ).extend(
        {
            cv.Optional(sensor_designator): sensor_schema
            for sensor_designator, sensor_schema in sensors.items()
        }
    )


async def sensors_to_code(config, sensors, registration_function):
    mitp_component = await cg.get_variable(config[CONF_MITSUBISHI_ITP_ID])

    # Sensors

    for sensor_designator, _ in sensors.items():
        if sensor_conf := config.get(sensor_designator):
            sensor_component = cg.new_Pvariable(sensor_conf[CONF_ID])

            await registration_function(sensor_component, sensor_conf)

            cg.add(getattr(mitp_component, "register_listener")(sensor_component))