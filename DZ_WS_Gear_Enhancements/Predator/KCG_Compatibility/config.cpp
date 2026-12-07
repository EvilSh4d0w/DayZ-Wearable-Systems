class CfgPatches
{
	class DZ_WS_Predator_KCG_Slots
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] = {"DZ_WS_Gear_Enhancements", "KCG_Battery"};
	};
};

class CfgVehicles
{
	class Inventory_Base;
	class KCG_T_Battery9V: Inventory_Base
	{
		inventorySlot[] = {"BatteryD", "DZ_WS_Predator_ClimateBattery"};
	};
	class KCG_T_Battery9V_Super: KCG_T_Battery9V
	{
		inventorySlot[] = {"BatteryD", "DZ_WS_Predator_ClimateBattery"};
	};
};
