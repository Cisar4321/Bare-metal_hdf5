# 2025-11-03T09:24:10.100743300
import vitis

client = vitis.create_client()
client.set_workspace(path="Vitis_LED")

comp = client.get_component(name="app_component")
status = comp.clean()

platform = client.get_component(name="zynq")
status = platform.build()

comp.build()

