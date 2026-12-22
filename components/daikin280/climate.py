import esphome.codegen as cg
from esphome.components import climate_ir
from esphome.types import ConfigType

AUTO_LOAD = ["climate_ir"]

daikin280_ns = cg.esphome_ns.namespace("daikin280")
Daikin280Climate = daikin280_ns.class_("Daikin280Climate", climate_ir.ClimateIR)

CONFIG_SCHEMA = climate_ir.climate_ir_with_receiver_schema(Daikin280Climate)


async def to_code(config: ConfigType) -> None:
    await climate_ir.new_climate_ir(config)
