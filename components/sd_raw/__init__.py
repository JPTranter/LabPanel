import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID

CONF_MOUNT_POINT = "mount_point"

sd_raw_ns = cg.esphome_ns.namespace("sd_raw")
SdRawComponent = sd_raw_ns.class_("SdRawComponent", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SdRawComponent),
        cv.Optional(CONF_MOUNT_POINT, default="/sd"): cv.string,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_mount_point(config[CONF_MOUNT_POINT]))
    # JPEG decoder for import_jpeg() (same library ESPHome's runtime_image uses)
    cg.add_library("JPEGDEC", "1.8.4", "https://github.com/bitbank2/JPEGDEC#1.8.4")
    # ESPHome disables FATFS by default (CONFIG_FATFS_LFN_NONE=y -> 8.3 names only); declare the
    # dependency so the card gets ISO-9660-level long file names (2026-12-25_flying_cars.rgb etc.)
    try:
        from esphome.components.esp32 import require_fatfs
        require_fatfs()
    except ImportError:
        pass
    cg.add_define("USE_SD_RAW")
