# 2025-11-30T18:03:25.958506800
import vitis

client = vitis.create_client()
client.set_workspace(path="HDF")

comp = client.get_component(name="app_component")
comp.build()

comp.build()

comp.build()

comp.build()

comp.build()

comp.build()

comp.build()

comp.build()

comp.build()

comp.build()

vitis.dispose()

