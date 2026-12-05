class DZ_WS_CyberCatProtection
{
	static bool IsSetPart(PlayerBase player, string slot, string type)
	{
		return DZ_WS_FilterProtection.IsSetPart(player, slot, type);
	}

	static bool HasCompleteSet(PlayerBase player)
	{
		if (!player)
			return false;

		if (!IsSetPart(player, "Headgear", "YRTSK_Cyber_Cat_Helmet"))
			return false;
		if (!IsSetPart(player, "Body", "YRTSK_Cyber_Cat_Torso"))
			return false;
		if (!IsSetPart(player, "Legs", "YRTSK_Cyber_Cat_Pants"))
			return false;
		if (!IsSetPart(player, "Gloves", "YRTSK_Cyber_Cat_Gloves"))
			return false;
		return IsSetPart(player, "Feet", "YRTSK_Cyber_Cat_Boots");
	}

	static GasMask_Filter GetFilter(PlayerBase player)
	{
		if (!HasCompleteSet(player))
			return null;

		EntityAI helmet = player.GetInventory().FindAttachmentByName("Headgear");
		return DZ_WS_FilterProtection.GetFilter(helmet, "DZ_WS_Cyber_Cat_Filter");
	}

	static void ConsumeFilter(PlayerBase player, float deltaT)
	{
		DZ_WS_FilterProtection.ConsumeFilter(GetFilter(player), deltaT);
	}
}

modded class AreaExposureMdfr
{
	override void OnTick(PlayerBase player, float deltaT)
	{
		super.OnTick(player, deltaT);
		DZ_WS_CyberCatProtection.ConsumeFilter(player, deltaT);
	}

	override void BleedingSourceCreateCheck(PlayerBase player)
	{
		if (DZ_WS_CyberCatProtection.GetFilter(player))
			return;

		super.BleedingSourceCreateCheck(player);
	}
}

modded class PluginTransmissionAgents
{
	override float TransmitAgentsEx(EntityAI source, EntityAI target, int pathway, int dose_size = 1000, int agents = 0)
	{
		if (g_Game.IsServer() && pathway == AGT_AIRBOURNE_CHEMICAL && agents == eAgents.CHEMICAL_POISON)
		{
			PlayerBase player = PlayerBase.Cast(target);
			if (player && DZ_WS_CyberCatProtection.GetFilter(player))
				return 0;
		}

		return super.TransmitAgentsEx(source, target, pathway, dose_size, agents);
	}
}
