import esphome.codegen as cg
import esphome.config_validation as cv

from esphome.components import smart_display
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

zonneplan_prices_ns = cg.esphome_ns.namespace(
    "zonneplan_prices"
)

ZonneplanPrices = zonneplan_prices_ns.class_(
    "ZonneplanPrices",
    cg.Component
)

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(ZonneplanPrices),
}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)

