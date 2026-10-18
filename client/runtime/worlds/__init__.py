from worlds.AutoWorld import AutoWorldRegister
from worlds.sfa.world import SFAWorld

network_data_package = {"games": {SFAWorld.game: SFAWorld.get_data_package_data()}}
