# 2025-10-22T10:23:39.585150500
import vitis

client = vitis.create_client()
client.set_workspace(path="Vitis_LED")

platform = client.get_component(name="zynq")
status = platform.build()

comp = client.get_component(name="app_component")
comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

status = platform.build()

comp.build()

vitis.dispose()

