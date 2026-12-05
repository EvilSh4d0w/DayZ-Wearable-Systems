class DZ_WS_EidolonProtection
{
	static bool HasCompleteSet(PlayerBase player)
	{
		if (!player)
			return false;

		if (!DZ_WS_FilterProtection.IsSetPart(player, "Headgear", "YRTSK_DEST_Eidolon_Helmet"))
			return false;
		if (!DZ_WS_FilterProtection.IsSetPart(player, "Body", "YRTSK_DEST_Eidolon_Torso"))
			return false;
		if (!DZ_WS_FilterProtection.IsSetPart(player, "Legs", "YRTSK_DEST_Eidolon_Pants"))
			return false;
		if (!DZ_WS_FilterProtection.IsSetPart(player, "Gloves", "YRTSK_DEST_Eidolon_Gloves"))
			return false;
		return DZ_WS_FilterProtection.IsSetPart(player, "Feet", "YRTSK_DEST_Eidolon_Boots");
	}

	static GasMask_Filter GetFilter(PlayerBase player)
	{
		if (!HasCompleteSet(player))
			return null;

		EntityAI helmet = player.GetInventory().FindAttachmentByName("Headgear");
		return DZ_WS_FilterProtection.GetFilter(helmet, "DZ_WS_Eidolon_Filter");
	}
}

modded class AreaExposureMdfr
{
	override void OnTick(PlayerBase player, float deltaT)
	{
		super.OnTick(player, deltaT);
		DZ_WS_FilterProtection.ConsumeFilter(DZ_WS_EidolonProtection.GetFilter(player), deltaT);
	}

	override void BleedingSourceCreateCheck(PlayerBase player)
	{
		if (DZ_WS_EidolonProtection.GetFilter(player))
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
			if (player && DZ_WS_EidolonProtection.GetFilter(player))
				return 0;
		}

		return super.TransmitAgentsEx(source, target, pathway, dose_size, agents);
	}
}
