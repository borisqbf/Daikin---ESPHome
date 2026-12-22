import esphome.codegen as cg
from esphome.components import climate_ir
from esphome.types import ConfigType

AUTO_LOAD = ["climate_ir"]

daikin200_ns = cg.esphome_ns.namespace("daikin200")
Daikin200Climate = daikin200_ns.class_("Daikin200Climate", climate_ir.ClimateIR)

CONFIG_SCHEMA = climate_ir.climate_ir_with_receiver_schema(Daikin200Climate)


async def to_code(config: ConfigType) -> None:
    await climate_ir.new_climate_ir(config)
