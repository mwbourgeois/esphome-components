import esphome.codegen as cg
from esphome.components import button
import esphome.config_validation as cv
from esphome.const import ENTITY_CATEGORY_CONFIG, ENTITY_CATEGORY_DIAGNOSTIC
from esphome.core import coroutine

from ...mitsubishi_itp import (
    CONF_MITSUBISHI_ITP_ID,
    MitsubishiUART,
    mitsubishi_itp_ns,
    require_function_codes_enabled,
)

CONF_FILTER_RESET_BUTTON = "filter_reset_button"
CONF_REFRESH_FUNCTION_CODES_BUTTON = "refresh_function_codes_button"

FilterResetButton = mitsubishi_itp_ns.class_(
    "FilterResetButton", button.Button, cg.Component
)
RefreshFunctionCodesButton = mitsubishi_itp_ns.class_(
    "RefreshFunctionCodesButton", button.Button, cg.Component
)

BUTTONS = {
    CONF_FILTER_RESET_BUTTON: button.button_schema(
        FilterResetButton,
        entity_category=ENTITY_CATEGORY_CONFIG,
        icon="mdi:restore",
    ),
    CONF_REFRESH_FUNCTION_CODES_BUTTON: button.button_schema(
        RefreshFunctionCodesButton,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        icon="mdi:tune",
    ),
}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_MITSUBISHI_ITP_ID): cv.use_id(MitsubishiUART),
    }
).extend(
    {
        cv.Optional(button_designator): button_schema
        for button_designator, button_schema in BUTTONS.items()
    }
)


def _final_validate(config):
    # The refresh_function_codes button requires the parent climate's
    # `function_codes: true` flag (which compiles in the read machinery and
    # the refresh_function_codes() method this button calls).
    if CONF_REFRESH_FUNCTION_CODES_BUTTON in config:
        require_function_codes_enabled("button")(config[CONF_MITSUBISHI_ITP_ID])
    return config


FINAL_VALIDATE_SCHEMA = _final_validate


@coroutine
async def to_code(config):
    muart_component = await cg.get_variable(config[CONF_MITSUBISHI_ITP_ID])

    # Buttons — only wire up the ones the user actually declared in yaml.
    for button_designator, _ in BUTTONS.items():
        if button_conf := config.get(button_designator):
            button_component = await button.new_button(button_conf)
            await cg.register_component(button_component, button_conf)
            await cg.register_parented(button_component, muart_component)
