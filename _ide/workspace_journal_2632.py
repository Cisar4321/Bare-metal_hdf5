# 2025-11-17T16:45:29.473449100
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

