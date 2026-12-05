class CfgPatches
{
	class DZ_WS_Gear_Enhancements
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] =
		{
			"DZ_Data",
			"DZ_Scripts",
			"DZ_Gear_Consumables",
			"DZ_Vehicles_Parts",
			"YRTSK_Predator_FREE",
			"YRTSK_Cyber_Cat_Main",
			"YRTSK_DESTINY_Pack",
			"YRTSK_DEST_Pack_4_Main",
			"YRTSK_DEST_Eidolon_Main",
			"YRTSK_ItemPack_Main",
			"YRTSK_Jetpack_Main"
		};
	};
};

class CfgMods
{
	class DZ_WS_Gear_Enhancements
	{
		type = "mod";
		dependencies[] = {"Game", "World", "Mission"};
		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"DZ_WS_Gear_Enhancements\Predator\Scripts\3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] =
				{
					"DZ_WS_Gear_Enhancements\Scripts\4_World",
					"DZ_WS_Gear_Enhancements\Predator\Scripts\4_World",
					"DZ_WS_Gear_Enhancements\Cyber_Cat\Scripts\4_World",
					"DZ_WS_Gear_Enhancements\Whisper\Scripts\4_World",
					"DZ_WS_Gear_Enhancements\Eidolon\Scripts\4_World"
				};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"DZ_WS_Gear_Enhancements\Predator\Scripts\5_Mission"};
			};
		};
	};
};

class CfgSlots
{
	class Slot_DZ_WS_Predator_ABC1
	{
		name = "DZ_WS_Predator_ABC1";
		displayName = "ABC-Filter 1";
	};
	class Slot_DZ_WS_Predator_ABC2
	{
		name = "DZ_WS_Predator_ABC2";
		displayName = "ABC-Filter 2";
	};
	class Slot_DZ_WS_Predator_BIO
	{
		name = "DZ_WS_Predator_BIO";
		displayName = "BIO-Filter";
	};
	class Slot_DZ_WS_Predator_ClimateBattery
	{
		name = "DZ_WS_Predator_ClimateBattery";
		displayName = "Klimabatterie";
	};
	class Slot_DZ_WS_Cyber_Cat_Filter
	{
		name = "DZ_WS_Cyber_Cat_Filter";
		displayName = "Giftgasfilter";
	};
	class Slot_DZ_WS_Whisper_Filter
	{
		name = "DZ_WS_Whisper_Filter";
		displayName = "Giftgasfilter";
	};
	class Slot_DZ_WS_Eidolon_Filter
	{
		name = "DZ_WS_Eidolon_Filter";
		displayName = "Giftgasfilter";
	};
};

class CfgVehicles
{
	class Inventory_Base;
	class Clothing;
	class Mich2001Helmet;

	class GasMask_Filter: Inventory_Base
	{
		inventorySlot[] += {"DZ_WS_Predator_ABC1", "DZ_WS_Predator_ABC2", "DZ_WS_Predator_BIO", "DZ_WS_Cyber_Cat_Filter", "DZ_WS_Whisper_Filter", "DZ_WS_Eidolon_Filter"};
	};
	class Battery9V: Inventory_Base
	{
		inventorySlot[] += {"DZ_WS_Predator_ClimateBattery"};
	};
	class CarBattery: Inventory_Base
	{
		inventorySlot[] += {"DZ_WS_Predator_ClimateBattery"};
	};
	class YRTSK_ItemPack_GasFilter: Inventory_Base
	{
		inventorySlot[] += {"DZ_WS_Predator_ABC1", "DZ_WS_Predator_ABC2"};
	};
	class YRTSK_ItemPack_Battery: Inventory_Base
	{
		inventorySlot[] += {"DZ_WS_Predator_ClimateBattery"};
	};
	class YRTSK_Jetpack_Battery: Inventory_Base
	{
		inventorySlot[] += {"DZ_WS_Predator_ClimateBattery"};
	};

	class YRTSK_Predator_FREE_Backpack: Clothing
	{
		attachments[] += {"DZ_WS_Predator_ABC1", "DZ_WS_Predator_ABC2", "DZ_WS_Predator_BIO", "DZ_WS_Predator_ClimateBattery"};
		varWetInit = 0;
		varWetMin = 0;
		varWetMax = 0;
	};
	class YRTSK_Predator_FREE_Helmet: Mich2001Helmet
	{
		attachments[] += {"BatteryD"};
		varWetInit = 0;
		varWetMin = 0;
		varWetMax = 0;
	};
	class YRTSK_Predator_FREE_Torso: Clothing
	{
		varWetInit = 0;
		varWetMin = 0;
		varWetMax = 0;
	};
	class YRTSK_Predator_FREE_Pants: Clothing
	{
		varWetInit = 0;
		varWetMin = 0;
		varWetMax = 0;
	};
	class YRTSK_Predator_FREE_Boots: Clothing
	{
		varWetInit = 0;
		varWetMin = 0;
		varWetMax = 0;
	};
	class YRTSK_Predator_FREE_Gloves: Clothing
	{
		varWetInit = 0;
		varWetMin = 0;
		varWetMax = 0;
		class Protection
		{
			biological = 0;
			chemical = 0;
		};
	};

	class YRTSK_Cyber_Cat_Helmet: Clothing
	{
		attachments[] += {"DZ_WS_Cyber_Cat_Filter"};
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_Cyber_Cat_Ears: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_Cyber_Cat_Torso: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_Cyber_Cat_Pants: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_Cyber_Cat_Gloves: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_Cyber_Cat_Boots: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};

	class YRTSK_DEST_Whisper_Helmet: Mich2001Helmet
	{
		attachments[] += {"DZ_WS_Whisper_Filter"};
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_DEST_Whisper_Torso: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_DEST_Whisper_Pants: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_DEST_Whisper_Gloves: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};
	class YRTSK_DEST_Whisper_Boots: Clothing
	{
		class Protection
		{
			chemical = 0;
		};
	};

	class YRTSK_DEST_Eidolon_Helmet: Mich2001Helmet
	{
		attachments[] += {"DZ_WS_Eidolon_Filter"};
	};
};
