# 2025-10-22T09:19:24.084303100
import vitis

client = vitis.create_client()
client.set_workspace(path="Vitis_LED")

platform = client.get_component(name="zynq")
status = platform.build()

vitis.dispose()

